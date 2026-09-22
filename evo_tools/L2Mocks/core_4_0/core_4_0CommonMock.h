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
 * core_4_0CommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class header file GTest L2 Test cases
    for core_4_0 Interfaces it uses Unique class object to handle C to CPP call transition.
 */

#ifndef CORE_4_0_MOCK_HEADER
#define CORE_4_0_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>


#ifdef __cplusplus
extern "C" {
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiaudio.h"
#include "hdisectn.h"
#include "hdicicam.h"
#ifdef CDI
#include "hdishim_pvr.h"
#include "shimip.h"
#include "hdishim_common.h"
#include "hdishim_av.h"
#endif


/* API includes */
#include "apitype.h"
#include "apisvm.h"
// Undefine INVALID_PARAMETER macro to prevent conflicts with enum definitions in other headers
#undef INVALID_PARAMETER
#include "apidev.h"
#include "apiprov.h"
#include "apigui.h"
#include "apigfx.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apiusrio.h"
#include "hditype.h"
#include "api_cmm.h"
#include "device.h"
#include "apinvram.h"
#include "api_ffs.h"
#include "apiofs.h"
#undef ERR_NO_CARRIER
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
/* #include "ipcutil_msg.h" */
#include "ipcutil.h"
#include "apiipc.h"
#include "coredbg.h"
#include "cmi_cmm.h"

#include "hdishim_av.h"
#include "hdishim_demux.h"
#include "apiplay.h"

#include "apidld.h"
#include "apidlddg.h"
#include "dldevent.h"
//#include "gfx_inproc_client_interface.h"

#include "memcfg.h"
#include "system_common.h"
#include "memman_api.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemitc_api.h"

#include "ipcutil_memman.h"
#include "provision_api.h"
#include "apinvram.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "comp_info.h"
#include "sienq.h"
#include "xconn.h"
#include "core_cfg.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "rtc.h"
#include "svmevent.h"
#include "plbsvm.h"
#include "dvb.h"
#include "si_nq.h"
#include "trgsvm.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "coredbg.h"
#include "svmdvbsi.h"
#include "ffs.h"
#include "play.h"

#if defined FFS_USED
#include "ffs_int.h"
#elif defined JFFS_USED
#include "jffs.h"
#endif
#include "dvbstrng.h"
#include "ofs.h"

#ifdef __cplusplus
#define class c_struct_class_member // Temporarily define 'class' to avoid keyword clash
#define operator c_struct_operator_member // Temporarily define 'class' to avoid keyword clash
#endif
#include "dfiltbuf.h"
#ifdef __cplusplus
#undef class // Restore 'class' as a keyword for C++
#undef operator // Restore 'operator' as a keword for C++
#endif

#include "low_spd.h"
#include "pes.h"
#include "nwplbsi.h"
/* GET - IP  CQ1134276 */
#include "coresock.h"
#include "netutils.h"

#include "diagerror.h"
#include "private_data.h"

#include "oob.h"
#include "cal_sienq.h"


/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "pmt_rcpb.h"
#include "svmvideo.h"
#include "svmaudio.h"
#include "fro_prod.h"
#include "svmmain.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "eitscan.h"
#include "nwf_prod.h"
#include "stepscan.h"
#include "context.h"
#include "core_cfg.h"
#include "svmdrm.h"
#include "null_cons_desc.h"
#include "api_cmm.h"
#include "svmlsd.h"
#include "svmsub.h"
#include "svmopctl.h"
#include "svmnvram.h"
#include "drv_adapt.h"
#include "svmttxt.h"
#include "device.h"
#include "locator.h"
#include "content_util.h"
#include "api_dai_sdk.h"
#include "event_property.h"



extern void InitSVMDsmccModule(void);
extern void InitSVMNDSPrivateTriggerModule(void);
extern MODULE *GetSVMDsmccModule (UBYTE module_indx);
extern MODULE * GetSVMNDSPrivateTriggerModule (UBYTE module_indx);
void MockUpdatePid(MODULE *self, USHORT service_id);
void MockDisablePid(MODULE *self);


#ifdef __cplusplus
}
#endif
#include "EvoMockBase.h"

typedef uint32_t SYSTEM_STATUS;

using namespace ::testing;

class Core_4_0CommonMock :public EvoModuleMock
{
public:
    virtual ~Core_4_0CommonMock(){}

    /* mock api */
    MOCK_METHOD(void, CoreDebugLog, (ULONG severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, va_list args), ());
    MOCK_METHOD(HDI_STATUS, CORESetDriverInfoVa, (const USHORT num_args, const UBYTE *version_str, va_list args), ());
    MOCK_METHOD(void, CoreDebug, (const char *msg_str, va_list args), ());
    MOCK_METHOD(HDI_STATUS, CORESetNumNvramBytesXt, (ULONG num_nvram_bytes), ());
    MOCK_METHOD(HDI_STATUS, CORESetAVDecodersXt, (DEVICE_NO av_decoders), ());
    MOCK_METHOD(HDI_STATUS, CORESetDecoderCapabilitiesXt, (DEVICE_NO device_no, DECODER_CAPABILITY *capabilities), ());
    MOCK_METHOD(HDI_STATUS, CORESetDecoderOutputXt, (DEVICE_NO decoder, DECODER_OUTPUT_CAPABILITY *capability), ());
    MOCK_METHOD(HDI_STATUS, COREResolveXconnectionXt, (XCONNECTION xconnection, DEVICE_NO *demux_device_p,
                PRODUCER_DEV_TYPE *prod_type_p, DEVICE_NO *prod_device_p,
                CONSUMER_DEV_TYPE *cons_type_p, DEVICE_NO *cons_device_p), ());
    MOCK_METHOD(HDI_STATUS, CORESetTimeCode, (ULONG time_code), ());
    MOCK_METHOD(HDI_STATUS, COREVideoUserDataTransferredXt, (DEVICE_NO decoder, VIDEO_USER_DATA user_field), ());
    MOCK_METHOD(HDI_STATUS, CORERequestVideoUserDataTransferXt, (DEVICE_NO decoder, VIDEO_USER_DATA user_field,
                USHORT pict_length, USHORT ud_length, VIDEO_USER_DATA_BUFFER *buffer_params_p), ());
    MOCK_METHOD(HDI_STATUS, CORESetAudioLimits, (BYTE min_level, BYTE max_level, BOOLEAN balance), ());
    MOCK_METHOD(HDI_STATUS, CORESetDigitalAudioDelayLimit, (DIGITAL_AUDIO_OUTPUT output, USHORT max_delay), ());
    MOCK_METHOD(HDI_STATUS, CORESetRfFrontendCapabilities, (DEVICE_NO dev_no, FRONTEND_CAPABILITIES *caps), ());
    MOCK_METHOD(HDI_STATUS, CORESetDemuxGroupCapabilities, (USHORT num_demux_groups, DEMUX_GROUP_CAPABILITIES *demux_group_caps), ());
    MOCK_METHOD(HDI_STATUS, COREPesTransferredXt, (DEVICE_NO device_no, UBYTE pes_data_filter_id, USHORT filter_qualifier), ());
    MOCK_METHOD(HDI_STATUS, CORERequestPesTransferXt, (DEVICE_NO device_no, UBYTE pes_data_filter_id,
                USHORT filter_qualifier, USHORT length, PACKET_TRANSFER_PARAMS *buffer_params_p), ());
    MOCK_METHOD(HDI_STATUS, COREPmtTransferXt, (XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData), ());
    MOCK_METHOD(HDI_STATUS, CORESetSupportedIRUnits, (UBYTE num_supported_ir), ());
    MOCK_METHOD(HDI_STATUS, COREGetSectionBuffer, (USHORT section_size, UBYTE **buffer_data_ptr_p, TAG *section_buffer_id_p), ());
    MOCK_METHOD(HDI_STATUS, COREFreeSectionBuffer, (TAG section_buffer_id), ());
    MOCK_METHOD(HDI_STATUS, COREReceivedEEDID, (USHORT length, void *buffer), ());
    MOCK_METHOD(HDI_STATUS, CORERequestEEDIDBufferXt, (USHORT length, void **buffer), ());
    MOCK_METHOD(HDI_STATUS, COREModemRxDataTransferred, (USHORT num_bytes_transferred), ());
    MOCK_METHOD(HDI_STATUS, CORERequestModemRxDataBuffer, (UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p), ());
    MOCK_METHOD(HDI_STATUS, CORECiSlotCapabilites, (USHORT slot_id, UBYTE num_of_tuner_devices, DEVICE_NO *array_of_tuner_numbers), ());
    MOCK_METHOD(HDI_STATUS, CORECiCaRegister, (), ());
    MOCK_METHOD(HDI_STATUS, CORECiCaListCaSystemId, (USHORT *list, USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiCaUnregister, (), ());
    MOCK_METHOD(HDI_STATUS, CORECiDtTimeRequest, (ULONG *utc_time, SHORT *local_offset), ());
    MOCK_METHOD(HDI_STATUS, CORECiHcTune, (USHORT network_id, USHORT original_network_id,
                USHORT transport_stream_id, USHORT service_id, USHORT reference,
                USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiHcReplace, (USHORT old_pid, USHORT new_pid, USHORT reference, USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiHcClear, (USHORT reference, USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiMmiOpen, (UBYTE mmi_id, USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiMmiClose, (UBYTE mmi_id, USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiInsertModule, (USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiExtractModule, (USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiMmiListAppli, (CI_MSG_INFO_APPLI_CHANGE *list_appli, USHORT slot_id), ());
    MOCK_METHOD(HDI_STATUS, CORECiMmiCmd, (UBYTE mmi_id, CI_MMI_TYPE mmi_type, CI_MMI_DATA *mmi_data, USHORT slot_id), ());
    MOCK_METHOD(STATUS, APIAbortNetworkSearch,(), ());
    MOCK_METHOD(STATUS, APIActivateSevenSegmentDigit, (UBYTE digit_number,UBYTE segments), ());
    MOCK_METHOD(STATUS, APIAddSecondsToNdsTime,(NDS_TIME *nds_time, LONG seconds), ());
    MOCK_METHOD(STATUS, APIAnsiTimeTypeToNdsTime,(const ULONG *ansi_time_t, NDS_TIME *nds_time), ());
    MOCK_METHOD(STATUS, APIBleep,(_in_ UBYTE duration), ());
    MOCK_METHOD(STATUS, APIBouquetName,(USHORT bouquet_id, UBYTE *name, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APIBouquetServiceRef,(UBYTE service_type, USHORT bouquet_id, USHORT service_number, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, APIClearTimerCallback, (ULONG timer_id), ());
    MOCK_METHOD(STATUS, XCGetCoreConnection, (XCONNECTION xconnection, CORE_CONNECTION **pccon), ());
    MOCK_METHOD(XC_DECODER_CONSUMER *, XCGetDecoderConsumer, (CORE_CONNECTION), ());
    MOCK_METHOD(BOOLEAN, GetCurrentServiceId, (CORE_CONNECTION *, USHORT *), ());
    MOCK_METHOD(void, UpdatePid, (MODULE *self, USHORT service_id), ());
    MOCK_METHOD(void,InitSVMVideoModule, (), ());
    MOCK_METHOD(void, InitSVMAudioModule, (), ());
    MOCK_METHOD(void, InitSVMLowSpdModule, (), ());
    MOCK_METHOD(void, InitSVMSubtitleModule, (), ());
    MOCK_METHOD(void, InitSVMTeletextModule, (), ());
    MOCK_METHOD(void, InitSVMDsmccModule, (), ());
    MOCK_METHOD(void, InitSVMNDSPrivateTriggerModule, (), ());
    MOCK_METHOD(MODULE *, GetSVMVideoModule, (UBYTE module_indx), ());
    MOCK_METHOD(MODULE *, GetSVMAudioModule, (UBYTE module_indx), ());
    MOCK_METHOD(MODULE *, GetSVMLowSpdModule, (UBYTE module_indx), ());
    MOCK_METHOD(MODULE *, GetSVMSubtitleModule, (UBYTE module_indx), ());
    MOCK_METHOD(MODULE *, GetSVMTeletextModule, (UBYTE module_indx), ());
    MOCK_METHOD(MODULE *, GetSVMDsmccModule, (UBYTE module_indx), ());
    MOCK_METHOD(MODULE *, GetSVMNDSPrivateTriggerModule, (UBYTE module_indx), ());
    MOCK_METHOD(void, ConvertDeviceTypeToSpecficConsType, (CORE_DEVICE_CLASS *dev_class, CONSUMER_DEV_TYPE *cons_dev_type), ());
    MOCK_METHOD(USHORT, XCGetServiceId, (CORE_CONNECTION *pcc), ());
    MOCK_METHOD(STATUS, ExtractStreamTypeFromPid, (USHORT service_id, UBYTE *stream_type, UBYTE *aac_type_byte, UBYTE *ac3_desc_type, USHORT es_pid, XCONNECTION xconnection), ());
    MOCK_METHOD(BOOLEAN, XCIsNWFilePlaybackXConnection, (XCONNECTION xconnection), ());
    MOCK_METHOD(BOOLEAN, IsNWFilePbkPMTUpdated, (XCONNECTION xconnection), ());
    MOCK_METHOD(BOOLEAN, IsNWFilePlaybackCodecChangeDetected, (XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, XCGetLock, (), ());
    MOCK_METHOD(STATUS, XCFreeLock, (), ());
    MOCK_METHOD(BOOLEAN, GetDigitalAudioInterfaceCapab, (), ());
    MOCK_METHOD(void, GetAudioPortInfo, (DIGITAL_AUDIO_OUTPUT_TYPE output_type,DIGITAL_AUDIO_PORT_INFO *audio_port_info), ());
    MOCK_METHOD(void, SetAudioPortInfo, (DIGITAL_AUDIO_PORT_INFO port_info), ());
    MOCK_METHOD(    IEC958_SUPPORT, GetIEC958Support, (), ());
    MOCK_METHOD(void, GetIEC958AudioSourceResult, (DIGITAL_AUDIO_SOURCES *audio_result), ());
    MOCK_METHOD(BOOLEAN, IsClearPidSupported, (DEVICE_NO device_no), ());
    MOCK_METHOD(XCONNID, GetXconnIdForAbrVod, (), ());
    MOCK_METHOD(STATUS, SetConsumerPids, (DEVICE_NO device_no, XCONNECTION xconnection, UBYTE num_components, ESDESC *es_desc), ());
    MOCK_METHOD(STATUS, TimerClearTimerEx, (UBYTE source_id, ULONG timer_id), ());
    MOCK_METHOD(void, ParsePMTForAudioComponents, ( UBYTE *section_data, AUDIO_COMPONENT_IN_PMT *audio_info_in_pmt, UBYTE* total_num_audio_in_pmt, UBYTE max_num_audios ), ());
    MOCK_METHOD(AUDIO_PREFERENCE, GetAudioTypePreference, (), ());
    MOCK_METHOD(DOLBYDIGITAL_STATUS, GetDolbyDigitalEnableStatus, (), ());
    MOCK_METHOD(STATUS, XCGetPmtContext, (XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context), ());
    MOCK_METHOD(void, CheckAndStopAudioFilePlay, (), ());
    MOCK_METHOD(SERVICE_CONTROL_STATUS, ServiceControlState, (CORE_CONNECTION *pcc), ());
    MOCK_METHOD(STATUS, TimerSetTimerEx, (ULONG *timer_id, ULONG delay, OS_EVENT *pevent,
                          UBYTE dest_id, UBYTE source_id, ULONG msg_ev ), ());
    MOCK_METHOD(STATUS, CONTEXT_GetContextByXconnection, (XCONNECTION xconn, CONTEXT **pcontext), ());
    MOCK_METHOD(BOOLEAN, IsModuleEnabled, (MODULE *module, CONTEXT *context), ());
    MOCK_METHOD(XCONNID, GetXconnIdForStreamFromVerticalDevice, (), ());
    MOCK_METHOD(STATUS, ExtractPcrPid, (USHORT service_id, USHORT *pcr_pid, XCONNECTION xconnection), ());
    MOCK_METHOD(void, UpdateNWFilePlaybackCodecChangeFlag, (XCONNECTION xconnection, BOOLEAN flag), ());
    MOCK_METHOD(void, GetCurrentServiceRef, (CORE_CONNECTION *pcc, SERVICE_REF *service_ref), ());
    MOCK_METHOD(void, ConvertXLocatorToDVB, (const XLOCATOR_EVENT *event_ref, DVB_EVENT_REF *dvb_event_ref), ());
    MOCK_METHOD(OS_STATUS, OSQEasyPostDlyLoop, (void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts), ());
    MOCK_METHOD(STATUS, AMSMGR_GenerateStreamStatus, (USHORT es_pid, PL_COMPONENT_STATUS *payload), ());
    MOCK_METHOD(STATUS, SearchPmtForCurrentAudioInfo, ( XCONNECTION xconnection, USHORT current_es_pid,
                ISO639 current_lang, CURRENT_AUDIO_INFO *audio_info, USHORT service_id ), ());
    MOCK_METHOD(STATUS, GetAudioPref, (LANG_PREF preference, ISO639 *lang), ());
    MOCK_METHOD(STATUS, GetSubtitlesPref, (LANG_PREF preference,ISO639 *lang), ());
    MOCK_METHOD(STATUS, ExtractComponentType, (USHORT service_id, UBYTE component_tag,
                COMPONENT_TYPE *component_type, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, ExtractSelectedComponentInfo, ( USHORT service_id, XCONNECTION xconnection,
                SELECTED_COMPONENT_INFO *comp_info), ());
    MOCK_METHOD(STATUS, ActionEnableCaService, (void *payload), ());
    MOCK_METHOD(OS_STATUS, OSQEasyPost,      (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                UBYTE source_id, UBYTE dest_id, ULONG msg_ev), ());
    MOCK_METHOD(STATUS, RESGetConsumerClass, (CORE_DEVICE_TYPE cons_type, CONSUMER_CLASS **cons_class), ());
    MOCK_METHOD(BOOLEAN, isAlternateLanguageMatched, (ULONG preflang, ULONG isolang), ());
    MOCK_METHOD(BOOLEAN, GetDolbyDigitalDecoderSupport, (), ());
    MOCK_METHOD(DOLBYDIGITAL_OPMODE, GetDolbyDigitalOperationalMode, (), ());
    MOCK_METHOD(void, GetIEC958OutputPref, (IEC958_OUTPUT_PREF* iec958Pref), ());
    MOCK_METHOD(void, SetIEC958AudioSourceResult, (DIGITAL_AUDIO_SOURCES audio_result), ());
    MOCK_METHOD(STATUS, XCGetXconnType, (XCONNECTION xconnection, XCONNTYPE * xconn_type), ());
    MOCK_METHOD(STATUS, XCGetDefaultContextPcc, (CORE_CONNECTION **pccon), ());
    MOCK_METHOD(BOOLEAN, IsAllMediaDevicesClosed, (), ());
    MOCK_METHOD(BOOLEAN, IsAudioResourcesReleased, (), ());
    MOCK_METHOD(XCONNECTION, XCGetAudioDecoderXconnection, (), ());
    MOCK_METHOD(void, DisablePid, (MODULE *self), ());
    MOCK_METHOD(STATUS, CONTEXT_HandlePendingSwap, (), ());
    MOCK_METHOD(STATUS, APICCaptionSetFonts,
        (CLIENT_FONT_EX *default_font, CLIENT_FONT_EX *font1, CLIENT_FONT_EX *font2, CLIENT_FONT_EX *font3,
         CLIENT_FONT_EX *font4, CLIENT_FONT_EX *font5, CLIENT_FONT_EX *font6, CLIENT_FONT_EX *font7), ());
    MOCK_METHOD(STATUS, APIChangeKeyHandlingMode, (KEY_HANDLING_MODE new_mode), ());
    MOCK_METHOD(STATUS, APIClearArea, (TAG area_tag, UBYTE bg_colour), ());
    MOCK_METHOD(STATUS, APIClientSelfDestroy, (IPC_CONNECTED_CLIENT *client), ());
    MOCK_METHOD(STATUS, APICloseIvg, (), ());
    MOCK_METHOD(STATUS, APIConfigureCompositePort, (BOOLEAN enable_composite), ());
    MOCK_METHOD(STATUS, APIContextPrioritisePipVideoPlane, (CONTEXT_ID context_id, BOOLEAN enable), ());
    MOCK_METHOD(STATUS, APIControlHardwareDevices, (HDW_CTRL_ACTION action_req), ());
    MOCK_METHOD(STATUS, APIConvertAnsiTimeToNdsTime, (struct tm *ansi_time,NDS_TIME *nds_time), ());
    MOCK_METHOD(STATUS, APIConvertLocalTimeToUtcTime, (NDS_TIME *nds_time), ());
    MOCK_METHOD(STATUS, APIConvertNdsTimeToAnsiTime, (NDS_TIME *nds_time, struct tm *ansi_time), ());	
    MOCK_METHOD(STATUS, APIConvertUtcTimeToLocalTime, (NDS_TIME *nds_time), ());
    MOCK_METHOD(STATUS, APICreatePlayer, (PLAYER_TYPE type, ULONG *handle), ());
    MOCK_METHOD(STATUS, APICreatePlayerSessionEx, (ULONG player_handle, ULONG *session_handle), ());
    MOCK_METHOD(STATUS, APICreateUserAgentString, (UBYTE *dest, const UBYTE *product, const UBYTE *version_str, UBYTE **comments, USHORT number_of_comments), ());
    MOCK_METHOD(STATUS, APICurrentComponentStatus, (SERVICE_REF *service, COMPONENT_TYPE component_type, COMPONENT_STATUS *component_status, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APICurrentServiceStatus, (SERVICE_REF *service, SERVICE_STATUS *status, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIDaiSdkSetCAInfo, (E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type), ());
    MOCK_METHOD(STATUS, APIDataServiceAction, (DATA_SERVICE_ACTION_TYPE ds_action, DATA_SERVICE_ACTION_PARAM *ds_action_param), ());
    MOCK_METHOD(STATUS, APIDcssStartReprogram, (DCSS_PROGRAM_DATA *reprogram_data), ());
    MOCK_METHOD(STATUS, APIDcssStopReprogram, (DCSS_VENDOR_TYPE odu_vendor_type), ());
	MOCK_METHOD(STATUS, APIDebug, (UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, va_list va), ());
    MOCK_METHOD(STATUS, APIDeleteObject, (TAG tag), ());
    MOCK_METHOD(STATUS, APIDestroyPlayer, (ULONG handle), ());
    MOCK_METHOD(STATUS, APIDestroyPlayerSession, (ULONG player_handle, ULONG session_handle), ());
    MOCK_METHOD(STATUS, APIDisableBouquet, (), ());
    MOCK_METHOD(STATUS, APIDisableEitService, (const SERVICE_REF *service_ref, TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, APIDownloadEMMPerformOperation, (DOWNLOAD_EMM_OPERATION emm_operation, DOWNLOAD_EMM_OPERATION_PARAM *emm_param), ());
    MOCK_METHOD(STATUS, APIDrawDataToStillPlane, (UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier), ());
    MOCK_METHOD(STATUS, APIEitscScanControl, (EITSC_SCAN_COMMAND eitsc_scan_cmd), ());
    MOCK_METHOD(STATUS, APIEnableAudioSync, (BOOLEAN enable), ());
    MOCK_METHOD(STATUS, APIEnableAVOutputPort, (AV_OUTPUT_PORT port, BOOLEAN enable), ());
    MOCK_METHOD(STATUS, APIEnableBouquet, (USHORT bouquet_id), ());
    MOCK_METHOD(STATUS, APIEnableBouquetEx, (ADDITIONAL_BOUQUET_INFO* bouquets, USHORT no_of_bouquets), ());
    MOCK_METHOD(STATUS, APIEnableComponent, (COMPONENT_TYPE component, BOOLEAN enable, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIEnableEitService, (const SERVICE_REF *service_ref, TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, APIEnableFeature, (FEATURE_ID feature, BOOLEAN enabled), ());
    MOCK_METHOD(STATUS, APIEnableGFXClients, (BOOLEAN gfx_actions_enable), ());
    MOCK_METHOD(STATUS, APIEnableIOVideoWindowsXt, (UBYTE video_op_group_id, BOOLEAN input_enable, BOOLEAN output_enable), ());
    MOCK_METHOD(STATUS, APIEnableIRReceiverPower, (BOOLEAN enabled), ());
    MOCK_METHOD(STATUS, APIEnableStillPlane, (BOOLEAN still_plane_enabled), ());
    MOCK_METHOD(STATUS, APIEnableTimeCodeEvent, (BOOLEAN bEnable), ());
    MOCK_METHOD(STATUS, APIEnableVideoPlane, (BOOLEAN video_plane_enabled), ());
    MOCK_METHOD(STATUS, APIEndTuningMonitoring, (XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIEnquireAudioLimits, (BYTE *min_level,BYTE *max_level,BOOLEAN *balance), ());
    MOCK_METHOD(STATUS, APIEnquireCurrentAudioIndex, (XCONNECTION xconnection,USHORT *audio_index), ());
    MOCK_METHOD(STATUS, APIEnquireDriverVersion, (const UBYTE **driver_version), ());
    MOCK_METHOD(STATUS, APIEnquireSTBIdentity, (STB_IDENTITY *identity), ());
    MOCK_METHOD(STATUS, APIEnquireSTBIdentityEx, (STB_IDENTITY_EX *identity_ex), ());
    MOCK_METHOD(STATUS, APIEnquireVideoParameters, (VIDEO_CONFIG *vc, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIEraseNvramComponentArea, (NVRAM_AREA_TYPE nvram_area_type), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_Close, (const ULONG file_id), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_CreateDirectory, (UBYTE *dir_name), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_Delete, (const UBYTE *filename), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_DeleteDirectory, (UBYTE *dir_name), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_GetAllActiveFileNames, (UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_GetFileInfo, (const UBYTE *filename, ULONG *file_id, ULONG *file_size), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_GetFileSize, (const ULONG file_id, ULONG *file_size), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_GetNoOfActiveFileNames, (UBYTE *dir_name, ULONG *p_no_of_active_files), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_Open, (const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size, const BOOLEAN create,  ULONG *file_id, const ULONG open_flag), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_Read, (const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_Write, (const ULONG file_id, const ULONG offset, const UBYTE *data, const ULONG length,const ULONG write_flag), ());
    MOCK_METHOD(void, APIFree, (void *p), ());
    MOCK_METHOD(STATUS, APIFreeOSDArea, (TAG area_tag), ());
    MOCK_METHOD(STATUS, APIGetABRDiagnosticParameter, (XCONNECTION xconn , void* diagnostic_info , UBYTE res), ());
    MOCK_METHOD(STATUS, APIGetActiveIfaceAndNWDevType, (IP_IF_TYPE *interface_type, NW_DEV_TYPE * nw_device_type), ());
    MOCK_METHOD(STATUS, APIGetAspectRatioAndDisplayFormat, (UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS *aspect_ratio,           DISPLAY_FORMAT *display_format, DF_OVERRIDE_TYPE* override_type), ());
    MOCK_METHOD(STATUS, APIGetAudioLangDescEx, (XCONNECTION xconnection, SERVICE_REF *service_ref, USHORT start_index, USHORT *total_num_audios, AUDIO_DESC_EX *descriptor), ());
    MOCK_METHOD(STATUS, APIGetAudioResourcesReleaseStatus, (BOOLEAN *is_released), ());
    MOCK_METHOD(STATUS, APIGetAudioRouting, (AUDIO_ROUTING *ar), ());
    MOCK_METHOD(STATUS, APIGetAVOutputPorts, (AVAIL_AV_PORTS *av_output_ports), ());
    MOCK_METHOD(STATUS, APIGetAVOutputPortStatus, (AV_OUTPUT_PORT port, BOOLEAN *enabled), ());
    MOCK_METHOD(STATUS, APIGetAVPortDiagnostics, (AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics), ());
    MOCK_METHOD(STATUS, APIGetAVPortEDID, (AV_OUTPUT_PORT av_port, UBYTE *edid_buffer, USHORT *pBuffer_len), ());
    MOCK_METHOD(STATUS, APIGetAVPortHDCPStatus, (AV_OUTPUT_PORT port, HDCP_STATUS *cp_status), ());
    MOCK_METHOD(STATUS, APIGetAVPortHotPlugStatus, (AV_OUTPUT_PORT port, BOOLEAN *connected), ());
    MOCK_METHOD(STATUS, APIGetAVPortResolution, (AV_OUTPUT_PORT port, VIDEO_MODE *mode), ());
    MOCK_METHOD(STATUS, APIGetAVPortVideoMode, (AV_OUTPUT_PORT port, USHORT video_mode_num, VIDEO_MODE_EXT *video_mode), ());
    MOCK_METHOD(STATUS, APIGetCommonXconnId, (XCONNECTION *xconn), ());
    MOCK_METHOD(STATUS, APIGetComponentDescriptor, (XCONNECTION xconnection, TABLE_TYPE table_type, COMPONENT_DESC_DATA *desc_input_data, void *info_buffer, USHORT *info_buffer_length), ());
    MOCK_METHOD(STATUS, APIGetComponentEsInfo, (XCONNECTION xconnection, ES_COMPONENT comp_type, MODULE_ES_INFO* info, UBYTE *num_of_modules), ());
    MOCK_METHOD(STATUS, APIGetContext, (CONTEXT_ID context_id, ULONG context_type_mask, CONTEXT *context), ());
    MOCK_METHOD(STATUS, APIGetContextIDbyXConnection, (XCONNECTION xconn, CONTEXT_ID *context_id), ());
    MOCK_METHOD(STATUS, APIGetCopyProtectionInfo, (XCONNECTION xconnection, ULONG *copy_protection_info), ());
    MOCK_METHOD(STATUS, APIGetCurrencyCodeFromCurrencyId, (USHORT currency_id, UBYTE *currency_code), ());
    MOCK_METHOD(STATUS, APIGetCurrentDisplayFormat, (UBYTE video_out_group_id, TV_ASPECT_RATIOS *aspect_ratio, DISPLAY_FORMAT *display_format), ());
    MOCK_METHOD(KEY_HANDLING_MODE, APIGetCurrentKeyHandlingMode, (), ());
    MOCK_METHOD(STATUS, APIGetCurrentSubtitleInfo, (LANG_PREF *preference, ISO639 *lang, SUBTITLE_INFO * subtitle_info, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIGetCurrentTransportRef, (XCONNECTION xconnection, TRANSPORT_REF *transport_ref), ());
    MOCK_METHOD(STATUS, APIGetDecodingComponentsInfo, (XCONNECTION xconnection, DECODING_COMP_INFO *pdec_info), ());
    MOCK_METHOD(STATUS, APIGetDeliveryDescByXconnection, (DELIVERY_DESC* delivery, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIGetDeliveryDescriptor, (const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery), ());
    MOCK_METHOD(STATUS, APIGetDeliveryDescriptors, (USHORT network_id, DELIVERY_DESC *delivery_desc, UBYTE *num_of_delivery_desc), ());
    MOCK_METHOD(STATUS, APIGetDescriptor, (DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,DESC_INPUT_DATA  desc_input, UBYTE* info_buffer,USHORT *info_buffer_length), ());
    MOCK_METHOD(STATUS, APIGetDeviceInfoByXconnection, (XCONNECTION xconnection, API_DEVICE_TYPE device_type, API_DEVICE_INFO *device_info), ());
    MOCK_METHOD(STATUS, APIGetDeviceTemperature, (API_DEVICE_TYPE device, API_DEVICE_NUMBER device_number, API_DEVICE_TEMPERATURE *temperature), ());
    MOCK_METHOD(STATUS, APIGetDeviceTemperatureState, (API_DEVICE_TYPE device_type,DEVICE_NO device_no,TEMP_WARNING_STATES *current_warning_state), ());
    MOCK_METHOD(STATUS, APIGetDiagErrorInfo, (DIAG_ERROR_TYPE error_type, DIAG_ERROR_INFO * error_info,UBYTE * size), ());
    MOCK_METHOD(STATUS, APIGetDiagnosticParameter, (DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter), ());
    MOCK_METHOD(STATUS, APIGetDiagnosticParameterEx, (DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter,ULONG nw_dev_type), ());
    MOCK_METHOD(STATUS, APIGetDigitalMuteStatus, (BOOLEAN *digital_mute), ());
    MOCK_METHOD(STATUS, APIGetDolbyDigitalEnableStatus, (DOLBYDIGITAL_STATUS *dd_status), ());
    MOCK_METHOD(STATUS, APIGetDolbyDigitalInfo, (DIGITAL_AUDIO_OUTPUT_TYPE audio_output , BOOLEAN *dd_decoder_present, DIGITAL_AUDIO_OUTPUT_FORMAT *audio_format, OPMODE_SUPPORT *op_mode_switching), ());
    MOCK_METHOD(STATUS, APIGetDolbyDigitalSupport, (BOOLEAN *dd_decoder_present, IEC958_SUPPORT *iec_958_support, OPMODE_SUPPORT *op_mode_switching), ());
    MOCK_METHOD(STATUS, APIGetDownloadDiagnostic, (DLD_DIAG_TYPE diag_type, DLD_DIAGNOSTIC *dld_diagnostic), ());
    MOCK_METHOD(STATUS, APIGetFDCAInfo, (FDCA_DATA_IDENTIFIER_TYPE type, SRC_TYPE_FOR_FDCA_INFO src_type, DLD_FDCA_INFO *fdca_info), ());
    MOCK_METHOD(STATUS, APIGetFrontEndTypes, (FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types), ());
    MOCK_METHOD(STATUS, APIHDMICECControl, (HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type, BOOLEAN hdmi_cec_control_state), ());
    MOCK_METHOD(STATUS, APIGetLastPcrAndPts, (XCONNECTION xconnection, COMPONENT_TYPE component, APP_PTS *pts, APP_PCR *pcr), ());
    MOCK_METHOD(STATUS, APIGetLinkageDescriptorEx, (LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info, USHORT start_index, USHORT *num_linkage_desc_info,         LINKAGE_DESC_INFO *linkage_desc_info), ());
    MOCK_METHOD(STATUS, APIGetLocalNdsCurrentTime, (NDS_TIME *nds_time), ());
    MOCK_METHOD(STATUS, APIGetLocalTimeOffsetSeconds, (LONG *seconds), ());
    MOCK_METHOD(STATUS, APIGetMuteStatus, (BOOLEAN *mute), ());
    MOCK_METHOD(STATUS, APIGetNITLinkageDescriptor, (USHORT network_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len,               SERVICE_REF* linkage_service), ());
    MOCK_METHOD(STATUS, APIGetNoOfContexts, (USHORT *max_no_contexts, USHORT *used_no_contexts), ());
    MOCK_METHOD(STATUS, APIGetNumAVPortVideoModes, (AV_OUTPUT_PORT port, USHORT *num_video_modes, BOOLEAN *ready), ());
    MOCK_METHOD(STATUS, APIGetNumberOfDeliveryDescriptors, (USHORT network_id, UBYTE delivery_tag, ULONG *num_descriptors), ());
    MOCK_METHOD(STATUS, APIGetNumberOfTuners, (FRONTEND_TYPE frontend_type, UBYTE *num_active_tuners , UBYTE *total_num_tuners), ());
    MOCK_METHOD(NW_DEV_TYPE, APIGetNWDevType, (), ());
    MOCK_METHOD(STATUS, APIGetOPPVEventPriceInfo, (DVB_EVENT_REF *event_reference, EVENT_PRICE_INFO *price_info), ());
    MOCK_METHOD(STATUS, APIGetOSTime, (ULONG *ticks), ());
    MOCK_METHOD(STATUS, APIGetPlayerError, (ULONG player_handle, ULONG session_handle, USHORT *player_error), ());
    MOCK_METHOD(STATUS, APIGetPlayerSessionParameter, (ULONG player_handle, ULONG session_handle, PLAYER_PARAMETER_TYPE parameter_type,                      PLAYER_PARAMETER *parameter), ());
    MOCK_METHOD(STATUS, APIGetPlayerStreamStatus, (ULONG player_handle, ULONG session_handle, PLAYER_STREAM_STATUS *stream_status), ());
    MOCK_METHOD(STATUS, APIGetPnPDeviceInfoList, (PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type), ());
    MOCK_METHOD(STATUS, APIGetPosition, (ULONG player_handle, ULONG session_handle, ULONG *position), ());
    MOCK_METHOD(STATUS, APIGetProvisionInformation, (PROV_INFO_TYPE prov_info_type, PROVISION_INFORMATION  *provision_info), ());
    MOCK_METHOD(STATUS, APIGetRandTimeBasedOnSTBIDsha256HashKey, (CA_STB_IDENTITY_EX  *ca_stb_identity_ex ,uint32_t  duration,uint32_t *rand), ());
    MOCK_METHOD(STATUS, APIGetReplacementServiceBATLinkage, (USHORT bouquet_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len,         SERVICE_REF* linkage_service), ());
    MOCK_METHOD(STATUS, APIGetRfSignalStrengthCapability, (FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, RF_STRENGTH_CAPABILITY *rf_strength_cap), ());
    MOCK_METHOD(STATUS, APIGetSoftwareDownloadScheduleInfo, (ULONG *time_to_start, BOOLEAN *is_available), ());
    MOCK_METHOD(STATUS, APIGetSpeed, (ULONG player_handle, ULONG session_handle, SHORT *speed_num, USHORT *speed_den), ());
    MOCK_METHOD(STATUS, APIGetStandby, (OPERATING_MODES *standby), ());
    MOCK_METHOD(STATUS, APIGetStartupOperatingMode, (OPERATING_MODES *operating_mode), ());
    MOCK_METHOD(STATUS, APIGetSTBOperatingMode, (OPERATING_MODES *mode), ());
    MOCK_METHOD(STATUS, APIGetSTBProperty, (ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length), ());
    MOCK_METHOD(STATUS, APIGetSubtitleInfo, (const SERVICE_REF *service_ref, USHORT language_number, ISO639 * language, SUBTITLE_INFO * subtitle_info,      XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIGetTableVersion, (const TABLE_TYPE table_type,TABLE_PARAMS *table_params, UBYTE *version_number, XCONNECTION xconn), ());
    MOCK_METHOD(STATUS, APIGetThirdPartySWInfo, (ULONG tps_id, THIRD_PARTY_SW_INFO *pswinfo), ());
    MOCK_METHOD(STATUS, APIGetTimeCode, (ULONG *timecode), ());
    MOCK_METHOD(STATUS, APIGetTSBufferLevel, (XCONNECTION xconnection, ULONG *pbufferlevel), ());
    MOCK_METHOD(STATUS, APIGetTunerSignalQuality, (FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, SIGNAL_QUALITY_XT *signal_quality), ());
    MOCK_METHOD(STATUS, APIGetTunerStatusEx, (FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, TUNER_STATUS *tuner_status), ());
    MOCK_METHOD(STATUS, APIGetUtcNdsCurrentTime, (NDS_TIME *nds_time), ());
    MOCK_METHOD(STATUS, APIGetVideoConfig, (VIDEO_CONFIG *video_config), ());
    MOCK_METHOD(STATUS, APIGetVideoOutputGroups, (AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups), ());
    MOCK_METHOD(STATUS, APIGetVideoPlaneEnableStatus, (BOOLEAN *video_plane_enabled), ());
    MOCK_METHOD(STATUS, APIGetVolume, (BYTE *left_level,BYTE *right_level), ());
    MOCK_METHOD(STATUS, APIGetXconnByType, (XCONNECTION *xconnection,  XCONNTYPE xconn_type), ());
    MOCK_METHOD(STATUS, APIGetXConnectionByType, (XCONNECTION *xconnection, XCONNTYPE conn_type), ());
    MOCK_METHOD(STATUS, APIGetXConnectionType, (XCONNECTION xconnection, XCONNTYPE *conn_type), ());
    MOCK_METHOD(STATUS, APIInitialiseContext, (CONTEXT *context, CONTEXT_ID *context_id), ());
    MOCK_METHOD(STATUS, APIInitiateManualDownload, (const SW_DWLD_TYPE  dwldtype, const USHORT sw_dwld_version), ());
    MOCK_METHOD(STATUS, APIInitiateThirdPartySWDld, (ULONG tps_id, ULONG device_id), ());
    MOCK_METHOD(STATUS, APIInitIvg, (UBYTE *szStartUrl), ());
    MOCK_METHOD(STATUS, APIInterfaceReset, (UBYTE *iface_name), ());
    MOCK_METHOD(STATUS, APIIsPassThroughAudioOnHDMI, (BOOLEAN *is_pass_through_audio), ());
    MOCK_METHOD(STATUS, APIIsThirdPartySWDldRequired, (ULONG tps_id, ULONG current_version), ());
    MOCK_METHOD(STATUS, APILogAMSInteractiveEvent, (ULONG app_id, ULONG provider_id, USHORT event_type, UBYTE *data, USHORT data_length), ());
	MOCK_METHOD(void *, APIMalloc, (size_t size), ());
    MOCK_METHOD(STATUS, APIManualTune, (DELIVERY_DESC *tuning_data, XCONNECTION xconnection), ());
    MOCK_METHOD(size_t, APIMemsize, (void *ptr), ());
    MOCK_METHOD(STATUS, APIMountStoragePartition, (UBYTE *mount_path, STORAGE_PARTITIONS_INFO *partition_info, ULONG mount_flag, FS_MOUNT_OPTIONS_INFO *mount_data), ());
    MOCK_METHOD(STATUS, APIMoveOutputVideoWindowXt, (UBYTE video_output_group_id, USHORT x, USHORT y, USHORT width, USHORT height,  USHORT steps), ());
    MOCK_METHOD(STATUS, APINdsTimeToAnsiTimeType, (const NDS_TIME *nds_time, ULONG *ansi_time_t), ());
    MOCK_METHOD(STATUS, APINetworkName, (UBYTE *name, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APINetworkServiceRef, (UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, APINotifySystemd, (SD_MW_STATE_NOTIFY index), ());
    MOCK_METHOD(STATUS, APINumAudioLangs, (const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APINumSubtitleLangs, (const SERVICE_REF * service_ref, USHORT * language_count, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIOfsConfigProxyServer, (PROXY_SERVER *proxy_config), ());
    MOCK_METHOD(STATUS, APIOfsConfigProxyServerEx, (PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEven), ());
    MOCK_METHOD(STATUS, APIOfsConfigReturnPath, (IP_NETWK_IFACE *netwk_if_config), ());
    MOCK_METHOD(STATUS, APIOfsConfigReturnPathEx, (IP_NETWK_IFACE *netwk_if_config, OFSFNCLBK OFSSendClientEvent), ());
    MOCK_METHOD(STATUS, APIOfsConfigUserAgent, (const UBYTE *user_agent), ());
    MOCK_METHOD(STATUS, APIOfsEnableWifiDevice, (UBYTE device_number, BOOLEAN select_flag), ());
    MOCK_METHOD(STATUS, APIOfsGetArchiveInformation, (OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info), ());
    MOCK_METHOD(STATUS, APIOfsGetCommLinkState, (COMM_LINK_IF_TYPE comm_link_type, UBYTE if_device_no, COMM_LINK_STATE * comm_link_state), ());
    MOCK_METHOD(STATUS, APIOfsGetObjectAttributes, (UBYTE *object_name, OFS_OBJECT_ATTRIBUTES *pobjectattr), ());
    MOCK_METHOD(STATUS, APIOfsGetObjectProperty, (OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property), ());
    MOCK_METHOD(STATUS, APIOfsObjectClose, (OBJ_TAG object_tag), ());
    MOCK_METHOD(STATUS, APIOfsObjectOpen, (const UBYTE *object_name, UBYTE  *open_mode, ULONG size, OBJ_TAG *object_tag), ());
    MOCK_METHOD(STATUS, APIOfsObjectOpenSync, (const UBYTE *object_name, UBYTE  *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag), ());
    MOCK_METHOD(STATUS, APIOfsObjectReadData, (OBJ_TAG object_tag, UBYTE *buffer, ULONG bytes_to_read, BOOLEAN sync_flag, ULONG *bytes_read), ());
    MOCK_METHOD(STATUS, APIOfsObjectRemove, (const UBYTE *object_name), ());
    MOCK_METHOD(STATUS, APIOfsObjectSeek, (OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset), ());
    MOCK_METHOD(STATUS, APIOfsObjectWriteData, (OBJ_TAG objtag, const UBYTE *pbuffer, ULONG bytes_to_write, BOOLEAN sync_flag, ULONG *bytes_written), ());
    MOCK_METHOD(STATUS, APIOfsReadStartUrlTriggerPayload, (TAG tag, UBYTE *ptr, UBYTE ptr_len), ());
    MOCK_METHOD(STATUS, APIOfsSelectNwDevAndPort, (NW_DEV_TYPE dev_type, USHORT port_index), ());
    MOCK_METHOD(STATUS, APIPcmPlayerInjectData, (PCM_AUDIO_DATA pcm_data), ());
    MOCK_METHOD(STATUS, APIPcmPlayerStopInjectingData, (), ());
    MOCK_METHOD(STATUS, APIPfEventDescription, (const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APIPfEventName, (const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_name, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APIPingRemoteHost, (const BYTE* remote_address, USHORT  timeout, USHORT max_retries, PINGFNCLBK ping_callback_fn, PING_HANDLE *ping_handle), ());
    MOCK_METHOD(STATUS, APIPingRemoteHostEx, (const BYTE* remote_address, USHORT  timeout, USHORT max_retries, ULONG nw_device_type, PINGFNCLBK ping_callback_fn,  PING_HANDLE *ping_handle), ());
    MOCK_METHOD(STATUS, APIPnPGetDevicePartitionType, (UBYTE device_number, PNP_PARTITION_TYPE *partition_type), ());
    MOCK_METHOD(PROVISION_STATUS, APIProvisionCheckIfProvisionStarting, (const uint8_t* app_name, BOOLEAN* prov_starting_immediate), ());
    MOCK_METHOD(PROVISION_STATUS, APIProvisionGetStatus, (const uint8_t* app_name, ottapp_prov_info* ott_info), ());
    MOCK_METHOD(void, APIProvisionSetOTTAppState, (PROVISION_INFO_APP_ID app_id,PROVISION_APP_STATE app_state,uint8_t* app_name), ());
    MOCK_METHOD(STATUS, APIReacquireAudioResources, (), ());
    MOCK_METHOD(STATUS, APIReadNVRAM, (NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr), ());
    MOCK_METHOD(void*, APIRealloc, (void *ptr, size_t size), ());
    MOCK_METHOD(STATUS, APIRefEventDescription, (const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APIRegisterAlternateFrontEndDeliveryDescriptor, (DELIVERY_DESC *delivery_desc), ());
    MOCK_METHOD(STATUS, APIRegisterBATPassphrase, (UBYTE num_bat_passphrases, BAT_PASSPHRASE *bat_passphrase), ());
    MOCK_METHOD(STATUS, APIRegisterFont, (CORE_FONT *font), ());
    MOCK_METHOD(unsigned int, APIRegisterForGFXKeyEvents, (), ());
    MOCK_METHOD(STATUS, APIRegisterInterfaceWithIPCServer, (MW_INTERFACE_INFO *intf_info), ());
    MOCK_METHOD(STATUS, APIRegisterNITPassphrase, (UBYTE num_nit_passphrases, NIT_PASSPHRASE *nit_passphrase), ());
    MOCK_METHOD(STATUS, APIRegisterRegion, (USHORT region), ());
    MOCK_METHOD(STATUS, APIRegisterSIMonitoringTS, (SERVICE_REF *service_ref, UBYTE num_of_ts, ULONG reserved), ());
    MOCK_METHOD(STATUS, APIRegisterSubtitleFonts, (const SUBTITLE_FONTS *subtitle_fonts, USHORT count), ());
    MOCK_METHOD(STATUS, APIRegisterTeletextTriplets, (const TELETEXT_TRIPLET_DETAILS * teletext_triplet_details, USHORT count), ());
    MOCK_METHOD(STATUS, APIReleaseAudioResources, (), ());
    MOCK_METHOD(STATUS, APIRequestEventInfo, (TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res), ());
    MOCK_METHOD(STATUS, APIRequestMinuteTick, (BOOLEAN enable), ());
    MOCK_METHOD(STATUS, APIRequestNVRAM, (NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes), ());
    MOCK_METHOD(STATUS, APIRequestOffscreenArea, (const OSDAREA *area, TAG *area_tag), ());
    MOCK_METHOD(STATUS, APIRequestOSDArea, (const OSDAREA *area, TAG *area_tag), ());
    MOCK_METHOD(STATUS, APIRequestSecondTick, (BOOLEAN enable), ());
    MOCK_METHOD(STATUS, APIRequestSignalQualityEvents, (BOOLEAN enable, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIRequestSignalQualityEventsXt, (BOOLEAN state, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIResetFrontEndInfoBySourceConnectionType, (SOURCE_CONNECTION_TYPE source_connection), ());
    MOCK_METHOD(void, APIResetSTB, (), ());
    MOCK_METHOD(STATUS, APISchEventDescription, (const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search), ());
    MOCK_METHOD(STATUS, APISchEventServiceGroup, (SERVICE_REF *service_reference, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event, UBYTE *num_events, BOOLEAN use_on_demand_requests), ());
    MOCK_METHOD(STATUS, APISchGetContentIdentifier, (USHORT event_id, SERVICE_REF service_ref, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier), ());
    MOCK_METHOD(STATUS, APISchGetEventInfoByRefEventNum, (const SERVICE_REF *nvod_ref, USHORT ref_event_number, BOOLEAN short_form_flag, NVOD_GENRE_REF_EVENT *p_event), ());
    MOCK_METHOD(STATUS, APISchNumRefEvent, (const SERVICE_REF *nvod_ref, USHORT *p_count), ());
    MOCK_METHOD(STATUS, APISchNumTimeShiftEvent, (const DVB_EVENT_REF *dvb_event_ref, USHORT *p_count), ());
    MOCK_METHOD(STATUS, APISchTimeShiftEvent, (const DVB_EVENT_REF *dvb_event_ref, USHORT ts_event_number, NVOD_TIME_SHIFT_EVENT *p_event), ());
    MOCK_METHOD(STATUS, APISelectComponent, (const SERVICE_REF *service_ref, UBYTE component_tag, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APISelectOverrideLanguageEx, (XCONNECTION xconn, ISO639 *language, COMPONENT_OVERRIDE_SELECTION_INFO *info), ());
    MOCK_METHOD(STATUS, APISelectOverrideLanguageInAdvanceEx, (XCONNECTION xconnection, COMPONENT_OVERRIDE_SELECTION_INFO *info, ISO639 *language,                SUBTITLE_INFO * subtitle_info, XCONNTYPE next_xconn_type), ());
    MOCK_METHOD(STATUS, APISendMsgToClient, (IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg, IPC_MSG_TYPE msg_type), ());
    MOCK_METHOD(STATUS, APISendSelfEvent, (ULONG event, void *payload, int payload_length), ());
    MOCK_METHOD(STATUS, APIServiceInfo, (const SERVICE_REF *service_ref, SERV_INFO *service_info), ());
    MOCK_METHOD(STATUS, APIServiceName, (const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APIServiceProvider, (const SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APIServiceRef, (UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, APIServiceRefToPseudoCh, (const SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, APIServiceType, (const SERVICE_REF *service_ref, UBYTE *service_type), ());
    MOCK_METHOD(STATUS, APISet22KHzTone, (const BOOLEAN b22KHzflag), ());
    MOCK_METHOD(STATUS, APISet525LineCompStd, (VIDEO_STANDARDS std), ());
    MOCK_METHOD(STATUS, APISet625LineCompStd, (VIDEO_STANDARDS std), ());
    MOCK_METHOD(STATUS, APISetActiveIRUnit, (UBYTE ir_unit), ());
    MOCK_METHOD(STATUS, APISetAlarmCall, (ULONG ticks), ());
    MOCK_METHOD(STATUS, APISetAlternateLangCode, (ALTERNATE_LANG_CODES *alt_lang_codes), ());
    MOCK_METHOD(STATUS, APISetAppExclusiveArea, (OSD_WINDOW *app_exclusive_area), ());
    MOCK_METHOD(STATUS, APISetAreaPalette, (TAG area_tag, const OSDYUVCOLOUR *palette), ());
    MOCK_METHOD(STATUS, APISetAspectRatioAndDisplayFormat, (UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio, DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type), ());
    MOCK_METHOD(STATUS, APISetAudioPreference, (AUDIO_PREFERENCE aud_preference), ());
    MOCK_METHOD(STATUS, APISetAudioPreferenceLanguage, (LANG_PREF preference, ISO639 *lang), ());
    MOCK_METHOD(STATUS, APISetAudioRouting, (AUDIO_ROUTING ar), ());
    MOCK_METHOD(STATUS, APISetAVPortPrefVideoModes, (AV_OUTPUT_PORT port, USHORT num_video_modes, const VIDEO_MODE *user_video_modes), ());
    MOCK_METHOD(STATUS, APISetAVPortResolution, (AV_OUTPUT_PORT port, VIDEO_MODE mode), ());
    MOCK_METHOD(STATUS, APISetBackground, (OSDYUVCOLOUR *colour_p), ());
    MOCK_METHOD(STATUS, APISetCaModemConfigure, (MODEM_PARAMS *configuration,    TELEPHONE_NUMBERS *phone_nos), ());
    MOCK_METHOD(STATUS, APISetCompositeVideoOutput, (CHANNEL_MODE channel_mode, UBYTE channel_number), ());
    MOCK_METHOD(STATUS, APISetConfigLNBEx, (UBYTE lnb_number, LNB_CONFIG_EX lnb_config_ex), ());
    MOCK_METHOD(STATUS, APISetConstrainedImageSize, (AV_OUTPUT_PORT port, USHORT horizontal, USHORT vertical), ());
    MOCK_METHOD(STATUS, APISetCoreConfigParam, (CORE_CONFIG_PARAM param, TAG config_data), ());
    MOCK_METHOD(STATUS, APISetCountryAndRegion, (COUNTRY_CODE country, UBYTE region), ());
    MOCK_METHOD(STATUS, APISetDefaultFreezeFrameMode, (VIDEO_STOP_MODES mode), ());
    MOCK_METHOD(STATUS, APISetDefaultVolume, (BYTE left_level,BYTE right_level), ());
    MOCK_METHOD(STATUS, APISetDefLineStandard, (DEF_LINE_STD def_standard), ());
    MOCK_METHOD(STATUS, APISetDeliveryType, (DELIVERY_DESC *default_params,void *info), ());
    MOCK_METHOD(STATUS, APISetDigitalAudioDelay, (DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay), ());
    MOCK_METHOD(STATUS, APISetDigitalAudioOutputPreference, (DIGITAL_AUDIO_OUTPUT_TYPE audio_output ,DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference), ());
    MOCK_METHOD(STATUS, APISetDigitalMuteStatus, (BOOLEAN digital_mute), ());
    MOCK_METHOD(STATUS, APISetDiSEqCSwitchMode, (DISEQC_SWITCH_MODE diseqc_mode), ());
    MOCK_METHOD(STATUS, APISetDisplayType, (TV_ASPECT_RATIOS display_type), ());
    MOCK_METHOD(STATUS, APISetDolbyDigitalEnableStatus, (DOLBYDIGITAL_STATUS dd_status), ());
    MOCK_METHOD(STATUS, APISetDolbyDigitalOperationalMode, (DOLBYDIGITAL_OPMODE dd_opmode), ());
    MOCK_METHOD(STATUS, APISetDownloadWiFiParameters, (WIFI_PARAMS *wifi_params), ());
    MOCK_METHOD(STATUS, APISetEEDIDPreference, (UBYTE  mode), ());
    MOCK_METHOD(STATUS, APISetEmailIndicator, (BOOLEAN on_off), ());
    MOCK_METHOD(STATUS, APISetEventCallback, (FP_SEND_CORE_EVENT_TO_APPLICATION fpEventCallbackFunction), ());
    MOCK_METHOD(STATUS, APISetFrontEndTypes, (FRONTEND_TYPE *frontend_type, UBYTE num_of_frontend_types), ());
    MOCK_METHOD(STATUS, APISetFrontPanelIndicator, (UBYTE indicator, BOOLEAN on), ());
    MOCK_METHOD(void, APISetHDCPCopyProtection, (XCONNECTION xconnection, BOOLEAN enable_hdcp), ());
    MOCK_METHOD(STATUS, APISetInputVideoWindowXt, (UBYTE video_out_group_id, USHORT horz_ratio, USHORT vert_ratio, USHORT width_ratio, USHORT height_ratio), ());
    MOCK_METHOD(STATUS, APISetKeyRepeatPeriod, (UBYTE hold_time, UBYTE repeat_period), ());
    MOCK_METHOD(STATUS, APISetLanguageTable, (const UBYTE *const table[], const ISO639 *lang, USHORT len), ());
    MOCK_METHOD(STATUS, APISetLineStandard, (BOOLEAN allow_625, BOOLEAN allow_525), ());
    MOCK_METHOD(STATUS, APISetLNBPower, (UBYTE lnb_no, BOOLEAN lnb_power, POLARISATION_MODES polarisation_mode), ());
    MOCK_METHOD(STATUS, APISetLocalTimeOffsetSeconds, (LONG seconds), ());
    MOCK_METHOD(STATUS, APISetMarkerEvent, (ULONG marker), ());
    MOCK_METHOD(STATUS, APISetMuteStatus, (BOOLEAN mute), ());
    MOCK_METHOD(STATUS, APISetNetworkId, (USHORT network_id), ());
    MOCK_METHOD(STATUS, APISetNetworkParameters, (NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type), ());
    MOCK_METHOD(STATUS, APISetNetworkSearchConfiguration, (NETWORK_SEARCH_CONFIG *config), ());
    MOCK_METHOD(STATUS, APISetNetworkSearchTable, (const USHORT table_entries, const DELIVERY_DESC *search_table), ());
    MOCK_METHOD(STATUS, APISetNumberOfTuners, (FRONTEND_TYPE frontend_type, UBYTE num_of_tuners), ());
    MOCK_METHOD(STATUS, APISetOSDLanguage, (const ISO639 *lang), ());
    MOCK_METHOD(STATUS, APISetOutputVideoWindowXt, (UBYTE video_out_group_id, USHORT x, USHORT y, USHORT width, USHORT height), ());
    MOCK_METHOD(STATUS, APISetPlayerSessionParameter, (ULONG player_handle, ULONG session_handle, PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter), ());
    MOCK_METHOD(STATUS, APISetPosition, (ULONG player_handle, ULONG session_handle, ULONG offset, UBYTE whence), ());
    MOCK_METHOD(STATUS, APISetProvisionInformation, (PROV_INFO_TYPE prov_info_type, PROVISION_INFORMATION  *provision_info), ());
    MOCK_METHOD(STATUS, APISetSatCRUserBandConfigType, (ULONG ub_set_used), ());
    MOCK_METHOD(STATUS, APISetSatCRUserBandInfoEx, (SATCR_USERBAND_INFO *satcr_ub_info, USHORT network_id), ());
    MOCK_METHOD(STATUS, APISetScartPin8, (SCART_PIN8_LEVELS vcr_pin8_level, SCART_PIN8_LEVELS tv_pin8_level), ());
    MOCK_METHOD(STATUS, APISetScartVideoFormat, (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format), ());
    MOCK_METHOD(STATUS, APISetScreenOffset, (SHORT horizontal, SHORT vertical), ());
    MOCK_METHOD(STATUS, APISetSiCountryCode, (COUNTRY_CODE country), ());
    MOCK_METHOD(STATUS, APISetSiDefaultLang, (ISO639 language), ());
    MOCK_METHOD(STATUS, APISetSiLang, (ISO639 language), ());
    MOCK_METHOD(STATUS, APISetSntpConfig, (SNTPC_CONFIG *server_details), ());
    MOCK_METHOD(STATUS, APISetSpeed, (ULONG player_handle, ULONG session_handle, SHORT speed_numerator, USHORT speed_denominator, ULONG position), ());
    MOCK_METHOD(STATUS, APISetSTBOperatingMode, (OPERATING_MODES mode, ULONG timer), ());
    MOCK_METHOD(STATUS, APISetSubtitleFont, (const FONT *font), ());
    MOCK_METHOD(STATUS, APISetSubtitlePreferenceLanguageEx, (LANG_PREF preference, ISO639 * lang, XCONNECTION xconnection, SUBTITLE_INFO * subtitle_info), ());
    MOCK_METHOD(STATUS, APISetSubtitleTypePreference, (SUBTITLE_TYPE_PREF subtitle_type), ());
    MOCK_METHOD(STATUS, APISetSubtitleUserPref, (SUBTITLE_USER_PREF sub_user_pref, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APISetTablePID, (TABLE_TYPE table_type, USHORT pid), ());
    MOCK_METHOD(STATUS, APISetTSBufferInputThreshold, (XCONNECTION xconnection, ULONG high_threshold, ULONG low_threshold), ());
    MOCK_METHOD(STATUS, APISetTimerCallback, (ULONG delay, TAG user_data, API_TIMER_CALLBACK timer_callback, ULONG *timer_id), ());
    MOCK_METHOD(STATUS, APISetVolume, (BYTE left_level,BYTE right_level), ());
    MOCK_METHOD(STATUS, APIShowArea, (TAG area_tag, BOOLEAN show), ());
    MOCK_METHOD(STATUS, APISprintf, (UBYTE charset, UBYTE *dest, const UBYTE *format, va_list va), ());
    MOCK_METHOD(STATUS, APIStartPlay, (ULONG player_handle, ULONG session_handle, GENERIC_EVENT_REF ev_ref, UBYTE *contentLocation, USHORT contentLocation_len,   ULONG start_position, ULONG stop_position, SHORT speed_num, USHORT speed_den, PLAY_PARAMS *play_params), ());
    MOCK_METHOD(STATUS, APIStartPlayerSession, (ULONG player_handle, ULONG session_handle), ());
    MOCK_METHOD(STATUS, APIStartTuningMonitoring, (const TUNING_MONITORING_INFO* tuning_mon_info, XCONNECTION* xconnection), ());
    MOCK_METHOD(STATUS, APIStartVideoDecoding, (XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIStopPlay, (ULONG player_handle, ULONG session_handle), ());
    MOCK_METHOD(STATUS, APIStopVideoDecoding, (VIDEO_STOP_MODES mode, XCONNECTION xconnection), ());
    MOCK_METHOD(STATUS, APIStoreDiagErrorInfo, (DIAG_ERROR_TYPE error_type, DIAG_ERROR_INFO * error_info, UBYTE size), ());
    MOCK_METHOD(STATUS, APIStrCat, (UBYTE *dest, const UBYTE *src), ());
    MOCK_METHOD(STATUS, APIStrCmp, (const UBYTE *string1, const UBYTE *string2, BOOLEAN *same), ());
    MOCK_METHOD(STATUS, APIStrCpy, (UBYTE *dest, const UBYTE *src), ());
    MOCK_METHOD(STATUS, APIStrnCpy, (UBYTE *dest, const UBYTE *src, USHORT count), ());
    MOCK_METHOD(STATUS, APIStrLen, (const UBYTE *string, USHORT *length), ());
    MOCK_METHOD(STATUS, APISwapContextComponents, (CONTEXT_ID context_a, CONTEXT_ID context_b), ());
    MOCK_METHOD(STATUS, APITriggerStreamRefresh, (COMPONENT_TYPE component_type), ());
    MOCK_METHOD(unsigned int, APIUnRegisterGXFKeyEvents, (), ());
    MOCK_METHOD(STATUS, APIUpdateAudioEncodingFormat, (ULONG encoding_format), ());
    MOCK_METHOD(STATUS, APIUpdateContext, (CONTEXT_ID context_id, CONTEXT *context, ULONG context_type_mask), ());
    MOCK_METHOD(STATUS, APIUpdateHDMIHotplugStatus, (BOOLEAN hotplug_status), ());
    MOCK_METHOD(STATUS, APIUpdateSoftwareDownloadInfo, (SW_DWLD_ACTION action, void * p_action_data), ());
    MOCK_METHOD(STATUS, APIWifiGetParam, (UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param), ());
    MOCK_METHOD(STATUS, APIWifiPerformOperation, (UBYTE device_number, WIFI_OPERATION_TYPE operation_type, WIFI_OPERATION_PARAM *operation_param), ());
    MOCK_METHOD(STATUS, APIWifiSetParam, (UBYTE device_number, WIFI_SET_PARAM_TYPE set_param_type, WIFI_SET_PARAM *set_param), ());
    MOCK_METHOD(STATUS, APIWriteNVRAM, (NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr), ());
    MOCK_METHOD(STATUS, APIXLocatorEventMake, (XBOOL valid_event_id, const DVB_EVENT_REF *p_dvb_event_ref, XLOCATOR_EVENT *p_xloc_event), ());
    MOCK_METHOD(STATUS, APIXSwitchSystemModeApp, (), ());
    MOCK_METHOD(STATUS, APIXSwitchSystemModeExternal, (), ());
    MOCK_METHOD(STATUS, APIDisableAllEitServices, (TABLE_TYPE table), ());

    /* Mock APIs for Schedule Order Management */
    MOCK_METHOD(STATUS, APICommenceScheduleOrder, (), ());
    MOCK_METHOD(STATUS, APIFinishScheduleOrder, (), ());

    /* Mock APIs for Network and Table Configuration */
    MOCK_METHOD(STATUS, APISetTableTimeOut, (TABLE_TYPE table_type, BOOLEAN Other, USHORT timeout), ());
    MOCK_METHOD(STATUS, APIGetTableTimeOut, (TABLE_TYPE table_type, BOOLEAN Other, USHORT *timeout), ());

    /* Mock APIs for Event Information Requests */
    MOCK_METHOD(STATUS, APICancelEventRequest, (ULONG flag, TAG tag), ());

    /* Mock APIs for TOT Offset Management */
    MOCK_METHOD(STATUS, APISetTOTOffsetReceivedFromGatway, (COUNTRY_CODE country, UBYTE region, LONG totOffset), ());

    /* Mock APIs for SKEVTB Table Acquisition */
    MOCK_METHOD(STATUS, APIEnableSKEVTBTableAcquisition, (TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, APIDisableSKEVTBTableAcquisition, (TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, APISetBDLServicesForSKEVTBAcquisition, (const SERVICE_REF *service_ref, USHORT num_bdl_services), ());

    /* Mock APIs for SI Update Notification */
    MOCK_METHOD(STATUS, APIRegisterSIUpdateNotification, (TABLE_TYPE si_table_type, TID_EXTENSIONS tid_extensions, XCONNECTION_HANDLE xconnection, NotifySIAvailableCallback notifySIAvailableCallback), ());
    MOCK_METHOD(STATUS, APIUnRegisterSIUpdateNotification, (TABLE_TYPE table_type), ());
	
	// Mock APIs for content_util.h public functions
    MOCK_METHOD(STATUS, CU_CreateContentIdentifier, (CU_CONTENT_SOURCE source, CU_CONTENT_TYPE type, void *content_data, unsigned char *content_identifier, unsigned long buffer_length), ());
#ifdef ENABLE_LP64_SUPPORT
    MOCK_METHOD(STATUS, CU_ReleaseContentIdReference, (UBYTE *content_identifier, CU_RELEASE_CONTENT_REF_TYPE content_data_type), ());
#endif
    MOCK_METHOD(STATUS, CU_GetContentType, (unsigned char *content_identifier, CU_CONTENT_TYPE *type), ());
    MOCK_METHOD(STATUS, CU_GetContentSource, (unsigned char *content_identifier, CU_CONTENT_SOURCE *source), ());
    MOCK_METHOD(STATUS, CU_GetContentReference, (unsigned char *content_identifier, CU_GET_CONTENT_REF_TYPE content_data_type, void *content_data, unsigned long buffer_length), ());
	
	// Mocked public APIs from apinvram.h
    MOCK_METHOD(STATUS, APIResizeNVRAM, (NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes), ());

#ifdef ENABLE_NVM_DEBUG_PROFILE
    MOCK_METHOD(STATUS, APIReadNVRAM_Debug, (NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE *field_name), ());
    MOCK_METHOD(STATUS, APIWriteNVRAM_Debug, (NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE *field_name), ());
#endif
    MOCK_METHOD(ULONG, APICalculateNVRAMAreaChecksum, (NVRAM_AREA_TYPE nvram_area_type), ());
    MOCK_METHOD(ULONG, APICalculateNVRAMBlockChecksum, (NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT length), ());
    MOCK_METHOD(STATUS, APIGetNVRAMSize, (NVRAM_AREA_TYPE area_type, USHORT *size), ());
    MOCK_METHOD(STATUS, APIRequestNVRAMEx, (NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes), ());
    MOCK_METHOD(STATUS, APIReadNVRAMEx, (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr), ());
    MOCK_METHOD(STATUS, APIWriteNVRAMEx, (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr), ());
    MOCK_METHOD(STATUS, APIResizeNVRAMEx, (NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes), ());
    MOCK_METHOD(ULONG, APICalculateNVRAMAreaChecksumEx, (NVRAM_AREA_TYPE nvram_area_type), ());
    MOCK_METHOD(ULONG, APICalculateNVRAMBlockChecksumEx, (NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG length), ());
    MOCK_METHOD(STATUS, APIGetNVRAMSizeEx, (NVRAM_AREA_TYPE area_type, ULONG *size), ());
    MOCK_METHOD(STATUS, APIGetNvmManagerCorruptionStatus, (NVRAM_AREA_TYPE area_type, BOOLEAN *corruption_status), ());
    MOCK_METHOD(STATUS, APIResetNvmManagerCorruptionStatus, (NVRAM_AREA_TYPE area_type), ());
	
	// Mocked public APIs from apisvm.h
    MOCK_METHOD(STATUS, APIEnquireAudioPreferenceLanguage, (LANG_PREF preference, ISO639 *lang), ());
    MOCK_METHOD(STATUS, APIEnquireSubtitlePreferenceLanguage, (LANG_PREF preference, ISO639 *lang), ());
    MOCK_METHOD(STATUS, APIGet525LineCompStd, (VIDEO_STANDARDS *std), ());
    MOCK_METHOD(STATUS, APIGet625LineCompStd, (VIDEO_STANDARDS *std), ());
    MOCK_METHOD(STATUS, APIGetAudioPreference, (AUDIO_PREFERENCE *aud_preference), ());
    MOCK_METHOD(STATUS, APIGetCompositeVideoOutput, (CHANNEL_MODE *mode, UBYTE *ch), ());
    MOCK_METHOD(STATUS, APIGetDefaultFreezeFrameMode, (VIDEO_STOP_MODES *mode), ());
    MOCK_METHOD(STATUS, APIGetDefaultVolume, (BYTE *left_level, BYTE *right_level), ());
    MOCK_METHOD(STATUS, APIGetDefLineStandard, (DEF_LINE_STD *def_standard), ());
    MOCK_METHOD(STATUS, APIGetDisplayType, (TV_ASPECT_RATIOS *display_type), ());
    MOCK_METHOD(STATUS, APIGetLineStandard, (BOOLEAN *allowed_625, BOOLEAN *allowed_525), ());
    
    /* Mock APIs for bit processing/section retrieval */
    MOCK_METHOD(UBYTE, RetrieveByteFromSection, (UBYTE *inbytes, USHORT *bits_processed), ());
    MOCK_METHOD(USHORT, RetrieveShortFromSection, (UBYTE *inbytes, USHORT *bits_processed), ());
    
    /* Mock APIs for provision management */
    MOCK_METHOD(PROVISION_STATUS, PROVISION_ManualTrigger, (uint8_t* app_name), ());
    MOCK_METHOD(void, Provision_RegisterClient, (uint8_t* client_name, PROVSTAT_NOTIFICATION_CB call_back), ());
    
    /* Mock APIs for RCS ID retrieval */
    MOCK_METHOD(char*, GetMHCoreiEngineRcsId, (), ());
    MOCK_METHOD(char*, GetMHCoreVMEngineRcsId, (), ());
    MOCK_METHOD(char*, GetMHCoreBrowserRcsId, (), ());
    MOCK_METHOD(char*, GetMHCoreAppmgrRcsId, (), ());
    MOCK_METHOD(char*, GetMHCoreApplicationRcsId, (), ());
    MOCK_METHOD(char*, GetMHCoreAppEngineRcsId, (), ());
    MOCK_METHOD(char*, GetMHCoreRcsId, (), ());
    MOCK_METHOD(char*, GetReceiverSwVersion, (), ());
    MOCK_METHOD(char*, GetMHCoreGraphicsInfrRcsId, (), ());
    MOCK_METHOD(char*, GetMHCoreXtvserRcsId, (), ());
    /* GetMHCoreEPGEngineRcsId is provided by the real epgengver.c in the
     * epgengine L2 target (PR #1784) -- excluded there via
     * -DEPGENGINE_PROVIDES_REAL_VERSION_GETTERS to avoid a "multiple
     * definition" linker error. Other targets still get it from this mock. */
#ifndef EPGENGINE_PROVIDES_REAL_VERSION_GETTERS
    MOCK_METHOD(char*, GetMHCoreEPGEngineRcsId, (), ());
#endif
    MOCK_METHOD(char*, GetMhcAcmRcsId, (), ());
    
    /* Mock APIs for PF Event Enquiry */
    MOCK_METHOD(STATUS, APIPfCommenceEventPFEnquiry, (), ());
    MOCK_METHOD(STATUS, APIPfFinishEventPFEnquiry, (), ());
    MOCK_METHOD(STATUS, APIPfEvent, (const SERVICE_REF *service_ref, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *event_id), ());
    MOCK_METHOD(STATUS, APIPfEventRating, (const DVB_EVENT_REF *dvb_event_ref, UBYTE *parental_rating), ());
    MOCK_METHOD(STATUS, APIPfEventContent, (const DVB_EVENT_REF *dvb_event_ref, UBYTE *content, UBYTE *user), ());
    
    /* Mock APIs for Schedule Grid Window Events */
    MOCK_METHOD(STATUS, APISchGridWindowEventsRequest, (UBYTE flag, GRID_WINDOW_REQ *grid_req, TAG *request_handle, GRID_WINDOW_RESP *grid_resp), ());
    MOCK_METHOD(STATUS, APISchCancelGridWindowEventsRequest, (UBYTE flag, TAG *request_handle), ());
    
    /* Mock APIs for Event Property */
    MOCK_METHOD(STATUS, APIRequestEventProperty, (const EVENT_PROPERTY_REQUEST *request, EVENT_PROPERTY_RESPONSE *response, ULONG *request_handle), ());
    MOCK_METHOD(STATUS, APICancelEventPropertyRequest, (ULONG request_handle), ());
    MOCK_METHOD(STATUS, APIGetEventPropertySync, (DVB_EVENT_REF event, EVENT_PROPERTY *event_property, UBYTE *num_properties), ());
    
    /* Mock APIs for Series CRID and Event Info */
    MOCK_METHOD(STATUS, APISchGetSeriesCridInfo, (DVB_EVENT_REF event_ref, CRID_INFO *crid_info), ());
    MOCK_METHOD(STATUS, APISchGetEventInfoByEventId, (const DVB_EVENT_REF *dvb_event_ref, GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size), ());
    MOCK_METHOD(STATUS, APISchGetEventInfoByTime, (const SERVICE_REF *service_ref, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event), ());
    
    /* Mock APIs for Extended Event Info */
    MOCK_METHOD(STATUS, APIGetExtendedEventInfo, (SERVICE_REF *service_reference, USHORT event_id, EXTENDED_EVENT_INFO *event_info), ());
    MOCK_METHOD(STATUS, APIRetrieveExtendedEventInfo, (const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, USHORT *max_size, BOOLEAN time_search), ());
    MOCK_METHOD(STATUS, APIGetEventRepeatInfo, (const DVB_EVENT_REF *event_reference, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info), ());

    /* Mock APIs for File Manager */
    MOCK_METHOD(STATUS, FMInit, (const FAT *flash_files), ());
    
    /* Mock APIs for DNS Hostname Resolution */
    MOCK_METHOD(int, gethostbynameex, (char *name, int dns_query_flag, ASYNC_DNS_QUERY * async_dns_query, PFHOSTENT *p_host), ());
    
    /* Mock APIs for Time Conversion */
    MOCK_METHOD(TIME_STAMP, ConvertNdsTimeToTimeStamp, (const NDS_TIME *p_ndsTime), ());
    
    /* Mock APIs for Key Press Tracking */
    MOCK_METHOD(STATUS, APIGetTicksSinceLastKeyPress, (ULONG *num_ticks), ());
    
    /* Mock APIs for Schedule EPG Information */
    MOCK_METHOD(STATUS, APIGetSchEpgInformation, (SERVICE_REF service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length), ());
    
    /* Mock APIs for Record/Replay Access Info */
    MOCK_METHOD(STATUS, APIPfGetRecordReplayAccessInfo, (DESC_INPUT_DATA desc_input, UBYTE *access_info, UBYTE num_bytes), ());
    MOCK_METHOD(STATUS, APIGetRecordReplayAccessInfoEx, (TABLE_TYPE table_type, DESC_INPUT_DATA desc_input, UBYTE *access_info, UBYTE num_bytes), ());
    
    /* Mock APIs for SDT and EIT Initialization */
    MOCK_METHOD(STATUS, InitSdtMode, (TABLE_TYPE mode), ());
    MOCK_METHOD(STATUS, InitEitServices, (ULONG num_services, UBYTE *num_days), ());

    /* Mock APIs for Restart Catchup Capabilities */
    MOCK_METHOD(STATUS, APIGetRestartCatchupCapabilities, (RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj), ());
    
    /* Mock APIs for NCI NVRAM Erase */
    MOCK_METHOD(void, NCIEraseNdsNvram, (UBYTE value), ());
    MOCK_METHOD(STATUS, APIOfsGetObjectNameList, (UBYTE *ofs_url, USHORT *no_of_objects, OBJECT_REQUEST *object_request, OBJ_NAME_LIST *obj_name_list), ());
    MOCK_METHOD(STATUS, APIOfsGetNoOfObjects, (UBYTE *ofs_url, UBYTE *obj_path, USHORT *no_of_objects), ());
    MOCK_METHOD(STATUS, CLIENT_GetTPListAppInfo, (void *app_info), ());

    /* Mock APIs for CORE_ functions used by casm (ca_core.h) */
    MOCK_METHOD(int, CORE_PostApplicationEvent, (ULONG event, void *payload, int payload_length), ());
    MOCK_METHOD(BOOLEAN, CORE_IsFullScreenOSD, (), ());
    MOCK_METHOD(BOOLEAN, CORE_IsInteractiveAppRunning, (), ());
    MOCK_METHOD(HANDLE, CORE_MAlloc, (ULONG num_bytes), ());
    MOCK_METHOD(HANDLE, CORE_MLock, (const HANDLE handle), ());
    MOCK_METHOD(void, CORE_MUnlock, (const HANDLE handle), ());
    MOCK_METHOD(void, CORE_MFree, (const HANDLE handle), ());
    MOCK_METHOD(HANDLE, CORE_SetAlarm, (ULONG delay, void (*AlarmCallback)(HANDLE)), ());
    MOCK_METHOD(void, CORE_CancelAlarm, (HANDLE handle), ());
    MOCK_METHOD(TAG, CORE_DisplayBitmap, (USHORT x, USHORT y, const UBYTE *bitmap), ());
    MOCK_METHOD(void, CORE_ClearBitmap, (TAG tag), ());
    MOCK_METHOD(UBYTE, CORE_GetFrameTime, (), ());
    MOCK_METHOD(void, CORE_GuiAddSimpleGraphicObjectToListFromParms,
                (TAG *object, USHORT *parms, BOOLEAN fp_scroll, FP_ANIM_PROPS *fp_scroll_props), ());
    MOCK_METHOD(USHORT, CORE_GuiDisplayGraphicObject, (TAG go_tag), ());
    MOCK_METHOD(USHORT, CORE_GuiRemoveGraphicObject, (TAG go_tag), ());
    MOCK_METHOD(void *, CORE_GuiGetGraphicObjectMemory, (TAG go_tag), ());

    /* Mock APIs for additional CORE_ functions from ca_core.h (casm stubs) */
    MOCK_METHOD(void, CORE_CaStartDecoding, (TAG connection, USHORT elementary_pid), ());
    MOCK_METHOD(void, CORE_CaStopDecoding, (TAG connection, USHORT elementary_pid), ());
    MOCK_METHOD(UBYTE *, CORE_LockSISubTable, (HANDLE subtable_tag), ());
    MOCK_METHOD(void, CORE_UnlockSISubTable, (HANDLE subtable_tag), ());
    MOCK_METHOD(UBYTE *, CORE_NextSISubTableSection, (HANDLE subtable_tag), ());
    MOCK_METHOD(void, CORE_DisableSISubTable, (HANDLE handle), ());
    MOCK_METHOD(HANDLE, CORE_EnableSISubTable,
                (TAG connection, USHORT PID, const SUB_TABLE_ID *sub_table_id,
                 void (*FnSTAvailable)(HANDLE context)), ());
    MOCK_METHOD(USHORT, CORE_GetNdsPdtPid, (), ());
    MOCK_METHOD(int, CORE_DownloadSoftware, (const DOWNLOAD *download), ());
    MOCK_METHOD(int, CORE_SwitchSoftware, (ULONG software_version), ());
    MOCK_METHOD(int, CORE_GetCurrentTime, (struct tm *ansi_time), ());
    MOCK_METHOD(int, CORE_GetLocalTime, (struct tm *ansi_time), ());
    MOCK_METHOD(int, CORE_GetCurrentTimeSince1970, (ULONG *p_current_time), ());
    MOCK_METHOD(UBYTE *, CORE_GetWpFlashAddr, (TABLE_CODE flash_code), ());
    MOCK_METHOD(void, CORE_SetCciData, (ULONG x_connection, UBYTE cci_byte), ());
    MOCK_METHOD(void, CORE_InitialiseAntiTaping, (), ());
    MOCK_METHOD(void, CORE_ConfigureMacrovisionV6, (UBYTE length, UBYTE *data), ());
    MOCK_METHOD(void, CORE_ConfigureMacrovisionV7, (UBYTE length, UBYTE *data), ());
    MOCK_METHOD(HDI_STATUS, CORE_SetMacrovisionAntiTaping, (TAG xconnection, BOOLEAN taping_prevented), ());
    MOCK_METHOD(void, CORE_SetMaxEcmComponentsToSvm, (int max_components), ());
    MOCK_METHOD(USHORT, CORE_GetReportBackDiagStatus,
                (USHORT prev_status, RETURNPATH_OP_TYPE rp_op_type, CBS_STATUS rp_op_status), ());
    MOCK_METHOD(ETH_STATUS, CORE_GetEthernetInterfaceStatus, (), ());
    MOCK_METHOD(USHORT, CORE_EthernetDisconnect, (), ());
    MOCK_METHOD(USHORT, CORE_EthernetConnect,
                (BYTE *username, BYTE *password, UBYTE *phone_no, USHORT *modem_link_status), ());
    MOCK_METHOD(void, CORE_HandleDataToIrd, (UBYTE *buffer, LONG length), ());
    MOCK_METHOD(ULONG, CORE_GetDefaultDecXconn, (), ());
    MOCK_METHOD(ULONG, CORE_GetGlobalSIConnection, (), ());
    MOCK_METHOD(void, CORE_PurchaseDataBundle,
                (USHORT event_id, USHORT service_id, USHORT transport_stream_id,
                 USHORT original_network_id, UBYTE *purchase_bundle, TAG xconnection), ());
    MOCK_METHOD(int, CORE_PostApplicationEventEx,
                (ULONG event, void *payload, int payload_length, UBYTE queue_priority), ());
    MOCK_METHOD(void, CORE_GetIrdCaNumber, (ULONG *ca_number), ());
    MOCK_METHOD(int, CORE_ReadNvram,
                (int nvram_area_type, ULONG addr, ULONG data_length, void *data_addr), ());
    MOCK_METHOD(int, CORE_WriteNvram,
                (int nvram_area_type, ULONG addr, ULONG data_length, void *data_addr), ());
    MOCK_METHOD(int, CORE_RequestNvram, (int nvram_area_type, ULONG number_bytes), ());

};

#endif /* CORE_4_0_MOCK_HEADER */
