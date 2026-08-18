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
 * core_4_0CommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L2 Test cases
    for core_4_0 APIs. it uses Unique class object to handle C to CPP call transition.
 */

#include <cstdarg>
#include "core_4_0CommonMock.h"

SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];
OS_EVENT *SVM_EV_QUEUE;
OS_EVENT *APP_EV_QUEUE;
extern "C"
{

HDI_STATUS CORESetDriverInfo(const USHORT num_args, const UBYTE *version_str, ...)
{
    HDI_STATUS status;
    va_list args;

    va_start(args, version_str);
    status = GetInstance<Core_4_0CommonMock>().CORESetDriverInfoVa(num_args, version_str, args);
    va_end(args);

    return status;
}

HDI_STATUS CORESetNumNvramBytesXt(ULONG num_nvram_bytes)
{
    return GetInstance<Core_4_0CommonMock>().CORESetNumNvramBytesXt(num_nvram_bytes);
}

HDI_STATUS CORESetAVDecodersXt(DEVICE_NO av_decoders)
{
    return GetInstance<Core_4_0CommonMock>().CORESetAVDecodersXt(av_decoders);
}

HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no, DECODER_CAPABILITY *capabilities)
{
    return GetInstance<Core_4_0CommonMock>().CORESetDecoderCapabilitiesXt(device_no, capabilities);
}

HDI_STATUS CORESetDecoderOutputXt(DEVICE_NO decoder, DECODER_OUTPUT_CAPABILITY *capability)
{
    return GetInstance<Core_4_0CommonMock>().CORESetDecoderOutputXt(decoder, capability);
}

HDI_STATUS COREResolveXconnectionXt(XCONNECTION xconnection, DEVICE_NO *demux_device_p,
                                    PRODUCER_DEV_TYPE *prod_type_p, DEVICE_NO *prod_device_p,
                                    CONSUMER_DEV_TYPE *cons_type_p, DEVICE_NO *cons_device_p)
{
    return GetInstance<Core_4_0CommonMock>().COREResolveXconnectionXt(xconnection, demux_device_p,
                                                                       prod_type_p, prod_device_p,
                                                                       cons_type_p, cons_device_p);
}

HDI_STATUS CORESetTimeCode(ULONG time_code)
{
    return GetInstance<Core_4_0CommonMock>().CORESetTimeCode(time_code);
}

HDI_STATUS COREVideoUserDataTransferredXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field)
{
    return GetInstance<Core_4_0CommonMock>().COREVideoUserDataTransferredXt(decoder, user_field);
}

HDI_STATUS CORERequestVideoUserDataTransferXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field,
                                              USHORT pict_length, USHORT ud_length,
                                              VIDEO_USER_DATA_BUFFER *buffer_params_p)
{
    return GetInstance<Core_4_0CommonMock>().CORERequestVideoUserDataTransferXt(decoder, user_field,
                                                                                 pict_length, ud_length,
                                                                                 buffer_params_p);
}

HDI_STATUS CORESetAudioLimits(BYTE min_level, BYTE max_level, BOOLEAN balance)
{
    return GetInstance<Core_4_0CommonMock>().CORESetAudioLimits(min_level, max_level, balance);
}

HDI_STATUS CORESetDigitalAudioDelayLimit(DIGITAL_AUDIO_OUTPUT output, USHORT max_delay)
{
    return GetInstance<Core_4_0CommonMock>().CORESetDigitalAudioDelayLimit(output, max_delay);
}

HDI_STATUS CORESetRfFrontendCapabilities(DEVICE_NO dev_no, FRONTEND_CAPABILITIES *caps)
{
    return GetInstance<Core_4_0CommonMock>().CORESetRfFrontendCapabilities(dev_no, caps);
}

HDI_STATUS CORESetDemuxGroupCapabilities(USHORT num_demux_groups, DEMUX_GROUP_CAPABILITIES *demux_group_caps)
{
    return GetInstance<Core_4_0CommonMock>().CORESetDemuxGroupCapabilities(num_demux_groups, demux_group_caps);
}

HDI_STATUS COREPesTransferredXt(DEVICE_NO device_no, UBYTE pes_data_filter_id, USHORT filter_qualifier)
{
    return GetInstance<Core_4_0CommonMock>().COREPesTransferredXt(device_no, pes_data_filter_id, filter_qualifier);
}

HDI_STATUS CORERequestPesTransferXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                    USHORT filter_qualifier, USHORT length,
                                    PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    return GetInstance<Core_4_0CommonMock>().CORERequestPesTransferXt(device_no, pes_data_filter_id,
                                                                       filter_qualifier, length,
                                                                       buffer_params_p);
}

HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
    return GetInstance<Core_4_0CommonMock>().COREPmtTransferXt(xconnection, data_length, PmtData);
}

HDI_STATUS CORESetSupportedIRUnits(UBYTE num_supported_ir)
{
    return GetInstance<Core_4_0CommonMock>().CORESetSupportedIRUnits(num_supported_ir);
}

HDI_STATUS COREGetSectionBuffer(USHORT section_size, UBYTE **buffer_data_ptr_p, TAG *section_buffer_id_p)
{
    return GetInstance<Core_4_0CommonMock>().COREGetSectionBuffer(section_size, buffer_data_ptr_p, section_buffer_id_p);
}

HDI_STATUS COREFreeSectionBuffer(TAG section_buffer_id)
{
    return GetInstance<Core_4_0CommonMock>().COREFreeSectionBuffer(section_buffer_id);
}

HDI_STATUS COREReceivedEEDID(USHORT length, void *buffer)
{
    return GetInstance<Core_4_0CommonMock>().COREReceivedEEDID(length, buffer);
}

HDI_STATUS CORERequestEEDIDBufferXt(USHORT length, void **buffer)
{
    return GetInstance<Core_4_0CommonMock>().CORERequestEEDIDBufferXt(length, buffer);
}

HDI_STATUS COREModemRxDataTransferred(USHORT num_bytes_transferred)
{
    return GetInstance<Core_4_0CommonMock>().COREModemRxDataTransferred(num_bytes_transferred);
}

HDI_STATUS CORERequestModemRxDataBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    return GetInstance<Core_4_0CommonMock>().CORERequestModemRxDataBuffer(length, buffer_params_p);
}

HDI_STATUS CORECiSlotCapabilites(USHORT slot_id, UBYTE num_of_tuner_devices,
                                 DEVICE_NO *array_of_tuner_numbers)
{
    return GetInstance<Core_4_0CommonMock>().CORECiSlotCapabilites(slot_id, num_of_tuner_devices,
                                                                    array_of_tuner_numbers);
}

HDI_STATUS CORECiCaRegister(void)
{
    return GetInstance<Core_4_0CommonMock>().CORECiCaRegister();
}

HDI_STATUS CORECiCaListCaSystemId(USHORT *list, USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiCaListCaSystemId(list, slot_id);
}

HDI_STATUS CORECiCaUnregister(void)
{
    return GetInstance<Core_4_0CommonMock>().CORECiCaUnregister();
}

HDI_STATUS CORECiDtTimeRequest(ULONG *utc_time, SHORT *local_offset)
{
    return GetInstance<Core_4_0CommonMock>().CORECiDtTimeRequest(utc_time, local_offset);
}

HDI_STATUS CORECiHcTune(USHORT network_id, USHORT original_network_id,
                        USHORT transport_stream_id, USHORT service_id, USHORT reference,
                        USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiHcTune(network_id, original_network_id,
                                                           transport_stream_id, service_id,
                                                           reference, slot_id);
}

HDI_STATUS CORECiHcReplace(USHORT old_pid, USHORT new_pid, USHORT reference, USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiHcReplace(old_pid, new_pid, reference, slot_id);
}

HDI_STATUS CORECiHcClear(USHORT reference, USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiHcClear(reference, slot_id);
}

HDI_STATUS CORECiMmiOpen(UBYTE mmi_id, USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiMmiOpen(mmi_id, slot_id);
}

HDI_STATUS CORECiMmiClose(UBYTE mmi_id, USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiMmiClose(mmi_id, slot_id);
}

HDI_STATUS CORECiInsertModule(USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiInsertModule(slot_id);
}

HDI_STATUS CORECiExtractModule(USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiExtractModule(slot_id);
}

HDI_STATUS CORECiMmiListAppli(CI_MSG_INFO_APPLI_CHANGE *list_appli, USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiMmiListAppli(list_appli, slot_id);
}

HDI_STATUS CORECiMmiCmd(UBYTE mmi_id, CI_MMI_TYPE mmi_type, CI_MMI_DATA *mmi_data, USHORT slot_id)
{
    return GetInstance<Core_4_0CommonMock>().CORECiMmiCmd(mmi_id, mmi_type, mmi_data, slot_id);
}

void CoreDebug(const char *msg_str, ...)
{
    va_list args;

    va_start(args, msg_str);
    GetInstance<Core_4_0CommonMock>().CoreDebug(msg_str, args);
    va_end(args);
}

STATUS  APIAbortNetworkSearch()
{
    return GetInstance<Core_4_0CommonMock>().APIAbortNetworkSearch();
}

STATUS APIActivateSevenSegmentDigit (UBYTE digit_number, UBYTE segments)
{
    return GetInstance<Core_4_0CommonMock>().APIActivateSevenSegmentDigit(digit_number, segments);
}

STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    return GetInstance<Core_4_0CommonMock>().APIAddSecondsToNdsTime(nds_time, seconds);
}

STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    return GetInstance<Core_4_0CommonMock>().APIAnsiTimeTypeToNdsTime(ansi_time_t, nds_time);
}

STATUS APIBleep(_in_ UBYTE duration)
{
    return GetInstance<Core_4_0CommonMock>().APIBleep(duration);
}

STATUS APIBouquetName(USHORT bouquet_id, UBYTE *name, UBYTE max_size)
{
    return GetInstance<Core_4_0CommonMock>().APIBouquetName(bouquet_id, name, max_size);
}

STATUS APIBouquetServiceRef(UBYTE service_type, USHORT bouquet_id, USHORT service_number, SERVICE_REF *service_ref)
{
    return GetInstance<Core_4_0CommonMock>().APIBouquetServiceRef(service_type, bouquet_id, service_number, service_ref);
}

STATUS APIClearTimerCallback(ULONG timer_id)
{
    return(GetInstance<Core_4_0CommonMock>().APIClearTimerCallback(timer_id));
}

STATUS XCGetCoreConnection (XCONNECTION xconnection, CORE_CONNECTION **pccon)
{
    return GetInstance<Core_4_0CommonMock>().XCGetCoreConnection(xconnection, pccon);
}

XC_DECODER_CONSUMER dec_cons;
XC_DECODER_CONSUMER *XCGetDecoderConsumer(CORE_CONNECTION *pcc)
{
    return GetInstance<Core_4_0CommonMock>().XCGetDecoderConsumer(*pcc);
}

BOOLEAN GetCurrentServiceId(CORE_CONNECTION *pcc, USHORT *service_id)
{
    return GetInstance<Core_4_0CommonMock>().GetCurrentServiceId(pcc, service_id);
}

void UpdatePid(MODULE *self, USHORT service_id)
{
    GetInstance<Core_4_0CommonMock>().UpdatePid(self,service_id);
}

void InitSVMVideoModule(void)
{
    GetInstance<Core_4_0CommonMock>().InitSVMVideoModule();
}

void InitSVMAudioModule(void)
{
    GetInstance<Core_4_0CommonMock>().InitSVMAudioModule();
}

void InitSVMLowSpdModule(void)
{
    GetInstance<Core_4_0CommonMock>().InitSVMLowSpdModule();
}

void InitSVMSubtitleModule(void)
{
    GetInstance<Core_4_0CommonMock>().InitSVMSubtitleModule();
}

void InitSVMTeletextModule(void)
{
    GetInstance<Core_4_0CommonMock>().InitSVMTeletextModule();
}

void InitSVMDsmccModule(void)
{
    GetInstance<Core_4_0CommonMock>().InitSVMDsmccModule();
}

void InitSVMNDSPrivateTriggerModule(void)
{
    GetInstance<Core_4_0CommonMock>().InitSVMNDSPrivateTriggerModule();
}

MODULE * GetSVMVideoModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0CommonMock>().GetSVMVideoModule(module_indx));
}

MODULE * GetSVMAudioModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0CommonMock>().GetSVMAudioModule(module_indx));
}

MODULE* GetSVMLowSpdModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0CommonMock>().GetSVMLowSpdModule(module_indx));
}

MODULE * GetSVMSubtitleModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0CommonMock>().GetSVMSubtitleModule(module_indx));
}

MODULE * GetSVMTeletextModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0CommonMock>().GetSVMTeletextModule(module_indx));
}

MODULE *GetSVMDsmccModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0CommonMock>().GetSVMDsmccModule(module_indx));
}

MODULE * GetSVMNDSPrivateTriggerModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0CommonMock>().GetSVMNDSPrivateTriggerModule(module_indx));
}

void ConvertDeviceTypeToSpecficConsType(CORE_DEVICE_CLASS *dev_class, CONSUMER_DEV_TYPE *cons_dev_type)
{
    GetInstance<Core_4_0CommonMock>().ConvertDeviceTypeToSpecficConsType(dev_class, cons_dev_type);
}

USHORT XCGetServiceId(CORE_CONNECTION *pcc)
{
    return(GetInstance<Core_4_0CommonMock>().XCGetServiceId(pcc));
}

STATUS ExtractStreamTypeFromPid(USHORT service_id, UBYTE *stream_type, UBYTE *aac_type_byte, UBYTE *ac3_desc_type, USHORT es_pid, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0CommonMock>().ExtractStreamTypeFromPid(service_id, stream_type, aac_type_byte, ac3_desc_type, es_pid, xconnection));
}

BOOLEAN XCIsNWFilePlaybackXConnection (XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0CommonMock>().XCIsNWFilePlaybackXConnection (xconnection));
}

BOOLEAN IsNWFilePbkPMTUpdated(XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0CommonMock>().IsNWFilePbkPMTUpdated(xconnection));
}

BOOLEAN IsNWFilePlaybackCodecChangeDetected(XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0CommonMock>().IsNWFilePlaybackCodecChangeDetected(xconnection));
}

STATUS XCGetLock(void)
{
    return(GetInstance<Core_4_0CommonMock>().XCGetLock());
}

STATUS XCFreeLock()
{
    return(GetInstance<Core_4_0CommonMock>().XCFreeLock());
}

BOOLEAN GetDigitalAudioInterfaceCapab(void)
{
    return(GetInstance<Core_4_0CommonMock>().GetDigitalAudioInterfaceCapab());
}

void GetAudioPortInfo(DIGITAL_AUDIO_OUTPUT_TYPE output_type,DIGITAL_AUDIO_PORT_INFO *audio_port_info)
{
    GetInstance<Core_4_0CommonMock>().GetAudioPortInfo(output_type, audio_port_info);
}

void SetAudioPortInfo(DIGITAL_AUDIO_PORT_INFO port_info)
{
    GetInstance<Core_4_0CommonMock>().SetAudioPortInfo(port_info);
}

IEC958_SUPPORT GetIEC958Support(void)
{
    return(GetInstance<Core_4_0CommonMock>().GetIEC958Support());
}

void GetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES *audio_result)
{
    GetInstance<Core_4_0CommonMock>().GetIEC958AudioSourceResult(audio_result);
}

BOOLEAN IsClearPidSupported(DEVICE_NO device_no)
{
    return(GetInstance<Core_4_0CommonMock>().IsClearPidSupported(device_no));
}

XCONNID GetXconnIdForAbrVod(void)
{
    return(GetInstance<Core_4_0CommonMock>().GetXconnIdForAbrVod());
}

STATUS SetConsumerPids (DEVICE_NO device_no, XCONNECTION xconnection, UBYTE num_components, ESDESC *es_desc)
{
    return(GetInstance<Core_4_0CommonMock>().SetConsumerPids (device_no, xconnection, num_components, es_desc));
}

STATUS TimerClearTimerEx (UBYTE source_id, ULONG timer_id)
{
    return(GetInstance<Core_4_0CommonMock>().TimerClearTimerEx(source_id, timer_id));
}

void ParsePMTForAudioComponents( UBYTE *section_data, AUDIO_COMPONENT_IN_PMT *audio_info_in_pmt, UBYTE* total_num_audio_in_pmt, UBYTE max_num_audios )
{
    GetInstance<Core_4_0CommonMock>().ParsePMTForAudioComponents(section_data, audio_info_in_pmt, total_num_audio_in_pmt, max_num_audios );
}

AUDIO_PREFERENCE GetAudioTypePreference(void)
{
    return(GetInstance<Core_4_0CommonMock>().GetAudioTypePreference());
}

DOLBYDIGITAL_STATUS GetDolbyDigitalEnableStatus(void)
{
    return(GetInstance<Core_4_0CommonMock>().GetDolbyDigitalEnableStatus());
}

STATUS XCGetPmtContext(XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context)
{
    return(GetInstance<Core_4_0CommonMock>().XCGetPmtContext(xconnection,pmt_context));
}

void CheckAndStopAudioFilePlay(void)
{
    GetInstance<Core_4_0CommonMock>().CheckAndStopAudioFilePlay();
}

SERVICE_CONTROL_STATUS ServiceControlState(CORE_CONNECTION *pcc)
{
    return(GetInstance<Core_4_0CommonMock>().ServiceControlState(pcc));
}

STATUS TimerSetTimerEx(ULONG *timer_id, ULONG delay, OS_EVENT *pevent,
                      UBYTE dest_id, UBYTE source_id, ULONG msg_ev )
{
    return(GetInstance<Core_4_0CommonMock>().TimerSetTimerEx(timer_id, delay, pevent, dest_id, source_id, msg_ev));
}

STATUS CONTEXT_GetContextByXconnection(XCONNECTION xconn, CONTEXT **pcontext)
{
    return(GetInstance<Core_4_0CommonMock>().CONTEXT_GetContextByXconnection(xconn, pcontext));
}

BOOLEAN IsModuleEnabled(MODULE *module, CONTEXT *context)
{
    return(GetInstance<Core_4_0CommonMock>().IsModuleEnabled(module, context));
}

XCONNID GetXconnIdForStreamFromVerticalDevice(void)
{
    return(GetInstance<Core_4_0CommonMock>().GetXconnIdForStreamFromVerticalDevice());
}

STATUS ExtractPcrPid(USHORT service_id, USHORT *pcr_pid, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0CommonMock>().ExtractPcrPid(service_id, pcr_pid, xconnection));
}

void UpdateNWFilePlaybackCodecChangeFlag(XCONNECTION xconnection, BOOLEAN flag)
{
    GetInstance<Core_4_0CommonMock>().UpdateNWFilePlaybackCodecChangeFlag(xconnection, flag);
}

void GetCurrentServiceRef(CORE_CONNECTION *pcc, SERVICE_REF *service_ref)
{
    GetInstance<Core_4_0CommonMock>().GetCurrentServiceRef(pcc, service_ref);
}

void ConvertXLocatorToDVB(const XLOCATOR_EVENT *event_ref, DVB_EVENT_REF *dvb_event_ref)
{
    GetInstance<Core_4_0CommonMock>().ConvertXLocatorToDVB(event_ref, dvb_event_ref);
}

OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts)
{
    return (GetInstance<Core_4_0CommonMock>().OSQEasyPostDlyLoop(payload, payload_size, pevent, source_id, dest_id, msg_ev, delay, attempts));
}

STATUS AMSMGR_GenerateStreamStatus (USHORT es_pid, PL_COMPONENT_STATUS *payload)
{
    return (GetInstance<Core_4_0CommonMock>().AMSMGR_GenerateStreamStatus (es_pid, payload));
}

STATUS SearchPmtForCurrentAudioInfo( XCONNECTION xconnection, USHORT current_es_pid,
                                     ISO639 current_lang, CURRENT_AUDIO_INFO *audio_info, USHORT service_id )
{
    return (GetInstance<Core_4_0CommonMock>().SearchPmtForCurrentAudioInfo( xconnection, current_es_pid, current_lang, audio_info, service_id ));
}

STATUS GetAudioPref(LANG_PREF preference, ISO639 *lang)
{
    return (GetInstance<Core_4_0CommonMock>().GetAudioPref(preference, lang));
}

STATUS GetSubtitlesPref(LANG_PREF preference,ISO639 *lang)
{
    return (GetInstance<Core_4_0CommonMock>().GetSubtitlesPref(preference, lang));
}

STATUS ExtractComponentType(USHORT service_id, UBYTE component_tag,
                            COMPONENT_TYPE *component_type, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().ExtractComponentType(service_id, component_tag, component_type, xconnection));
}

STATUS ExtractSelectedComponentInfo( USHORT service_id, XCONNECTION xconnection,
                                     SELECTED_COMPONENT_INFO *comp_info)
{
    return (GetInstance<Core_4_0CommonMock>().ExtractSelectedComponentInfo(service_id, xconnection, comp_info));
}

STATUS ActionEnableCaService(void *payload)
{
    return (GetInstance<Core_4_0CommonMock>().ActionEnableCaService(payload));
}

OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    return (GetInstance<Core_4_0CommonMock>().OSQEasyPost(payload, payload_size, pevent, source_id, dest_id, msg_ev));
}

STATUS RESGetConsumerClass(CORE_DEVICE_TYPE cons_type, CONSUMER_CLASS **cons_class)
{
    return (GetInstance<Core_4_0CommonMock>().RESGetConsumerClass(cons_type, cons_class));
}

BOOLEAN isAlternateLanguageMatched(ULONG preflang, ULONG isolang)
{
    return (GetInstance<Core_4_0CommonMock>().isAlternateLanguageMatched(preflang,isolang));
}

BOOLEAN GetDolbyDigitalDecoderSupport(void)
{
    return (GetInstance<Core_4_0CommonMock>().GetDolbyDigitalDecoderSupport());
}

DOLBYDIGITAL_OPMODE GetDolbyDigitalOperationalMode (void)
{
    return (GetInstance<Core_4_0CommonMock>().GetDolbyDigitalOperationalMode());
}

void GetIEC958OutputPref(IEC958_OUTPUT_PREF* iec958Pref)
{
    GetInstance<Core_4_0CommonMock>().GetIEC958OutputPref(iec958Pref);
}

void SetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES audio_result)
{
    GetInstance<Core_4_0CommonMock>().SetIEC958AudioSourceResult(audio_result);
}

STATUS XCGetXconnType(XCONNECTION xconnection, XCONNTYPE * xconn_type)
{
    return (GetInstance<Core_4_0CommonMock>().XCGetXconnType(xconnection, xconn_type));
}

STATUS XCGetDefaultContextPcc(CORE_CONNECTION **pccon)
{
    return (GetInstance<Core_4_0CommonMock>().XCGetDefaultContextPcc(pccon));
}

BOOLEAN IsAllMediaDevicesClosed(void)
{
    return (GetInstance<Core_4_0CommonMock>().IsAllMediaDevicesClosed());
}

XCONNECTION XCGetAudioDecoderXconnection(void)
{
    return (GetInstance<Core_4_0CommonMock>().XCGetAudioDecoderXconnection());
}

void DisablePid(MODULE *self)
{
    GetInstance<Core_4_0CommonMock>().DisablePid(self);
}

STATUS CONTEXT_HandlePendingSwap(void)
{
    return (GetInstance<Core_4_0CommonMock>().CONTEXT_HandlePendingSwap());
}

STATUS APICCaptionSetFonts(CLIENT_FONT_EX *default_font, CLIENT_FONT_EX *font1, CLIENT_FONT_EX *font2, CLIENT_FONT_EX *font3,
         CLIENT_FONT_EX *font4, CLIENT_FONT_EX *font5, CLIENT_FONT_EX *font6, CLIENT_FONT_EX *font7)
{
    return (GetInstance<Core_4_0CommonMock>().APICCaptionSetFonts(default_font, font1, font2, font3, font4, font5, font6, font7));
}

STATUS APIChangeKeyHandlingMode(KEY_HANDLING_MODE new_mode)
{
    return (GetInstance<Core_4_0CommonMock>().APIChangeKeyHandlingMode(new_mode));
}

STATUS APIClearArea(TAG area_tag, UBYTE bg_colour)
{
    return (GetInstance<Core_4_0CommonMock>().APIClearArea(area_tag, bg_colour));
}

STATUS APIClientSelfDestroy(IPC_CONNECTED_CLIENT *client)
{
    return (GetInstance<Core_4_0CommonMock>().APIClientSelfDestroy(client));
}

STATUS APICloseIvg()
{
    return (GetInstance<Core_4_0CommonMock>().APICloseIvg());
}

STATUS APIConfigureCompositePort(BOOLEAN enable_composite)
{
    return (GetInstance<Core_4_0CommonMock>().APIConfigureCompositePort(enable_composite));
}

STATUS APIContextPrioritisePipVideoPlane(CONTEXT_ID context_id, BOOLEAN enable)
{
    return (GetInstance<Core_4_0CommonMock>().APIContextPrioritisePipVideoPlane(context_id, enable));
}

STATUS APIControlHardwareDevices(HDW_CTRL_ACTION action_req)
{
    return (GetInstance<Core_4_0CommonMock>().APIControlHardwareDevices(action_req));
}

STATUS APIConvertAnsiTimeToNdsTime(struct tm *ansi_time,NDS_TIME *nds_time)
{
    return (GetInstance<Core_4_0CommonMock>().APIConvertAnsiTimeToNdsTime(ansi_time, nds_time));
}

STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
    return (GetInstance<Core_4_0CommonMock>().APIConvertLocalTimeToUtcTime(nds_time));
}

STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{
    return (GetInstance<Core_4_0CommonMock>().APIConvertNdsTimeToAnsiTime(nds_time, ansi_time));
}

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    return GetInstance<Core_4_0CommonMock>().APIConvertUtcTimeToLocalTime(nds_time);
}

STATUS APICreatePlayer(PLAYER_TYPE type, ULONG *handle)
{
    return GetInstance<Core_4_0CommonMock>().APICreatePlayer(type, handle);
}

STATUS APICreatePlayerSessionEx(ULONG player_handle, ULONG *session_handle)
{
    return GetInstance<Core_4_0CommonMock>().APICreatePlayerSessionEx(player_handle, session_handle);
}

STATUS APICreateUserAgentString(UBYTE *dest, const UBYTE *product, const UBYTE *version_str, UBYTE **comments, USHORT number_of_comments)
{
    return GetInstance<Core_4_0CommonMock>().APICreateUserAgentString(dest, product, version_str, comments, number_of_comments);
}

STATUS APICurrentComponentStatus(SERVICE_REF *service, COMPONENT_TYPE component_type, COMPONENT_STATUS *component_status, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APICurrentComponentStatus(service, component_type, component_status, xconnection));
}

STATUS APICurrentServiceStatus(SERVICE_REF *service, SERVICE_STATUS *status, XCONNECTION xconnection)
{
    return GetInstance<Core_4_0CommonMock>().APICurrentServiceStatus(service, status, xconnection);
}

STATUS APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type)
{
    return GetInstance<Core_4_0CommonMock>().APIDaiSdkSetCAInfo(ca_info_type);
}

STATUS APIDataServiceAction(DATA_SERVICE_ACTION_TYPE ds_action, DATA_SERVICE_ACTION_PARAM *ds_action_param)
{
    return GetInstance<Core_4_0CommonMock>().APIDataServiceAction(ds_action, ds_action_param);
}

STATUS APIDcssStartReprogram(DCSS_PROGRAM_DATA *reprogram_data)
{
    return (GetInstance<Core_4_0CommonMock>().APIDcssStartReprogram(reprogram_data));
}

STATUS APIDcssStopReprogram(DCSS_VENDOR_TYPE odu_vendor_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIDcssStopReprogram(odu_vendor_type));
}

STATUS APIDebug(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, ...)
{
    va_list va;
    va_start(va, msg);
    STATUS ret = GetInstance<Core_4_0CommonMock>().APIDebug(comp_id, file_name, func_name, line, severity, msg, va);
    va_end(va);
    return ret;
}

STATUS APIDeleteObject(TAG tag)
{
    return (GetInstance<Core_4_0CommonMock>().APIDeleteObject(tag));
}

STATUS APIDestroyPlayer(ULONG handle)
{
    return (GetInstance<Core_4_0CommonMock>().APIDestroyPlayer(handle));
}

STATUS APIDestroyPlayerSession(ULONG player_handle, ULONG session_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APIDestroyPlayerSession(player_handle, session_handle));
}

STATUS APIDisableBouquet()
{
    return (GetInstance<Core_4_0CommonMock>().APIDisableBouquet());
}

STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return (GetInstance<Core_4_0CommonMock>().APIDisableEitService(service_ref, table));
}

STATUS APIDownloadEMMPerformOperation(DOWNLOAD_EMM_OPERATION emm_operation, DOWNLOAD_EMM_OPERATION_PARAM *emm_param)
{
    return (GetInstance<Core_4_0CommonMock>().APIDownloadEMMPerformOperation(emm_operation, emm_param));
}

STATUS APIDrawDataToStillPlane(UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier)
{
    return (GetInstance<Core_4_0CommonMock>().APIDrawDataToStillPlane(i_frame, num_bytes, x, y, event_qualifier));
}

STATUS APIEitscScanControl(EITSC_SCAN_COMMAND eitsc_scan_cmd)
{
    return (GetInstance<Core_4_0CommonMock>().APIEitscScanControl(eitsc_scan_cmd));
}

STATUS APIEnableAudioSync(BOOLEAN enable)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableAudioSync(enable));
}

STATUS APIEnableAVOutputPort(AV_OUTPUT_PORT port, BOOLEAN enable)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableAVOutputPort(port, enable));
}

STATUS APIEnableBouquet(USHORT bouquet_id)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableBouquet(bouquet_id));
}

STATUS APIEnableBouquetEx(ADDITIONAL_BOUQUET_INFO* bouquets, USHORT no_of_bouquets)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableBouquetEx(bouquets, no_of_bouquets));
}

STATUS APIEnableComponent(COMPONENT_TYPE component, BOOLEAN enable, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableComponent(component, enable, xconnection));
}

STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableEitService(service_ref, table));
}

STATUS APIEnableFeature(FEATURE_ID feature, BOOLEAN enabled)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableFeature(feature, enabled));
}

STATUS APIEnableGFXClients(BOOLEAN gfx_actions_enable)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableGFXClients(gfx_actions_enable));
}

STATUS APIEnableIOVideoWindowsXt(UBYTE video_op_group_id, BOOLEAN input_enable, BOOLEAN output_enable)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableIOVideoWindowsXt(video_op_group_id, input_enable, output_enable));
}

STATUS APIEnableIRReceiverPower(BOOLEAN enabled)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableIRReceiverPower(enabled));
}

STATUS APIEnableStillPlane(BOOLEAN still_plane_enabled)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableStillPlane(still_plane_enabled));
}

STATUS APIEnableTimeCodeEvent(BOOLEAN bEnable)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableTimeCodeEvent(bEnable));
}

STATUS APIEnableVideoPlane(BOOLEAN video_plane_enabled)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableVideoPlane(video_plane_enabled));
}

STATUS APIEndTuningMonitoring(XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIEndTuningMonitoring(xconnection));
}

STATUS APIEnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireAudioLimits(min_level, max_level, balance));
}

STATUS APIEnquireCurrentAudioIndex(XCONNECTION xconnection,USHORT *audio_index)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireCurrentAudioIndex(xconnection, audio_index));
}

STATUS APIEnquireDriverVersion(const UBYTE **driver_version)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireDriverVersion(driver_version));
}

STATUS APIEnquireSTBIdentity(STB_IDENTITY *identity)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireSTBIdentity(identity));
}

STATUS APIEnquireSTBIdentityEx(STB_IDENTITY_EX *identity_ex)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireSTBIdentityEx(identity_ex));
}

STATUS APIEnquireVideoParameters(VIDEO_CONFIG *vc, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireVideoParameters(vc, xconnection));
}

STATUS APIEraseNvramComponentArea(NVRAM_AREA_TYPE nvram_area_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIEraseNvramComponentArea(nvram_area_type));
}

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_Close(file_id));
}

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_CreateDirectory(dir_name));
}

FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_Delete(filename));
}

FFS_ERROR APIFFS_DeleteDirectory(UBYTE *dir_name)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_DeleteDirectory(dir_name));
}

FFS_ERROR APIFFS_GetAllActiveFileNames(UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_GetAllActiveFileNames(dir_name, ffs_active_file_info));
}

FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id, ULONG *file_size)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_GetFileInfo(filename, file_id, file_size));
}

FFS_ERROR APIFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_GetFileSize(file_id, file_size));
}

FFS_ERROR APIFFS_GetNoOfActiveFileNames(UBYTE *dir_name, ULONG *p_no_of_active_files)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_GetNoOfActiveFileNames(dir_name, p_no_of_active_files));
}

FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size, const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_Open(filename, open_mode, file_size, create, file_id, open_flag));
}

FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_Read(file_id, offset, data, length));
}

FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data, const ULONG length,const ULONG write_flag)
{
    return (GetInstance<Core_4_0CommonMock>().APIFFS_Write(file_id, offset, data, length, write_flag));
}

void APIFree(void *p)
{
    GetInstance<Core_4_0CommonMock>().APIFree(p);
}

STATUS APIFreeOSDArea(TAG area_tag)
{
    return (GetInstance<Core_4_0CommonMock>().APIFreeOSDArea(area_tag));
}

STATUS APIGetABRDiagnosticParameter(XCONNECTION xconn , void* diagnostic_info , UBYTE res)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetABRDiagnosticParameter(xconn, diagnostic_info, res));
}

STATUS APIGetActiveIfaceAndNWDevType(IP_IF_TYPE *interface_type, NW_DEV_TYPE * nw_device_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetActiveIfaceAndNWDevType(interface_type, nw_device_type));
}

STATUS APIGetAspectRatioAndDisplayFormat(UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS *aspect_ratio, DISPLAY_FORMAT *display_format, DF_OVERRIDE_TYPE* override_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAspectRatioAndDisplayFormat(video_out_group_id, df_type, aspect_ratio, display_format, override_type));
}

STATUS APIGetAudioLangDescEx(XCONNECTION xconnection, SERVICE_REF *service_ref, USHORT start_index, USHORT *total_num_audios, AUDIO_DESC_EX *descriptor)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAudioLangDescEx(xconnection, service_ref, start_index, total_num_audios, descriptor));
}

STATUS APIGetAudioResourcesReleaseStatus(BOOLEAN *is_released)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAudioResourcesReleaseStatus(is_released));
}

STATUS APIGetAudioRouting(AUDIO_ROUTING *ar)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAudioRouting(ar));
}

STATUS APIGetAVOutputPorts(AVAIL_AV_PORTS *av_output_ports)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVOutputPorts(av_output_ports));
}

STATUS APIGetAVOutputPortStatus(AV_OUTPUT_PORT port, BOOLEAN *enabled)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVOutputPortStatus(port, enabled));
}

STATUS APIGetAVPortDiagnostics(AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVPortDiagnostics(port, diagnostics));
}

STATUS APIGetAVPortEDID(AV_OUTPUT_PORT av_port, UBYTE *edid_buffer, USHORT *pBuffer_len)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVPortEDID(av_port, edid_buffer, pBuffer_len));
}

STATUS APIGetAVPortHDCPStatus(AV_OUTPUT_PORT port, HDCP_STATUS *cp_status)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVPortHDCPStatus(port, cp_status));
}

STATUS APIGetAVPortHotPlugStatus(AV_OUTPUT_PORT port, BOOLEAN *connected)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVPortHotPlugStatus(port, connected));
}

STATUS APIGetAVPortResolution(AV_OUTPUT_PORT port, VIDEO_MODE *mode)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVPortResolution(port, mode));
}

STATUS APIGetAVPortVideoMode(AV_OUTPUT_PORT port, USHORT video_mode_num, VIDEO_MODE_EXT *video_mode)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAVPortVideoMode(port, video_mode_num, video_mode));
}

STATUS APIGetCommonXconnId(XCONNECTION *xconn)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCommonXconnId(xconn));
}

STATUS APIGetComponentDescriptor(XCONNECTION xconnection, TABLE_TYPE table_type, COMPONENT_DESC_DATA *desc_input_data, void *info_buffer, USHORT *info_buffer_length)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetComponentDescriptor(xconnection, table_type, desc_input_data, info_buffer, info_buffer_length));
}

STATUS APIGetComponentEsInfo(XCONNECTION xconnection, ES_COMPONENT comp_type, MODULE_ES_INFO* info, UBYTE *num_of_modules)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetComponentEsInfo(xconnection, comp_type, info, num_of_modules));
}

STATUS APIGetContext(CONTEXT_ID context_id, ULONG context_type_mask, CONTEXT *context)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetContext(context_id, context_type_mask, context));
}

STATUS APIGetContextIDbyXConnection(XCONNECTION xconn, CONTEXT_ID *context_id)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetContextIDbyXConnection(xconn, context_id));
}

STATUS APIGetCopyProtectionInfo(XCONNECTION xconnection, ULONG *copy_protection_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCopyProtectionInfo(xconnection, copy_protection_info));
}

STATUS APIGetCurrencyCodeFromCurrencyId(USHORT currency_id, UBYTE *currency_code)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCurrencyCodeFromCurrencyId(currency_id, currency_code));
}

STATUS APIGetCurrentDisplayFormat(UBYTE video_out_group_id, TV_ASPECT_RATIOS *aspect_ratio, DISPLAY_FORMAT *display_format)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCurrentDisplayFormat(video_out_group_id, aspect_ratio, display_format));
}

KEY_HANDLING_MODE APIGetCurrentKeyHandlingMode()
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCurrentKeyHandlingMode());
}

STATUS APIGetCurrentSubtitleInfo(LANG_PREF *preference, ISO639 *lang, SUBTITLE_INFO * subtitle_info, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCurrentSubtitleInfo(preference, lang, subtitle_info, xconnection));
}

STATUS APIGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCurrentTransportRef(xconnection, transport_ref));
}

STATUS APIGetDecodingComponentsInfo(XCONNECTION xconnection, DECODING_COMP_INFO *pdec_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDecodingComponentsInfo(xconnection, pdec_info));
}

STATUS APIGetDeliveryDescByXconnection(DELIVERY_DESC* delivery, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDeliveryDescByXconnection(delivery, xconnection));
}

STATUS APIGetDeliveryDescriptor(const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDeliveryDescriptor(transport_ref, delivery));
}

STATUS APIGetDeliveryDescriptors(USHORT network_id, DELIVERY_DESC *delivery_desc, UBYTE *num_of_delivery_desc)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDeliveryDescriptors(network_id, delivery_desc, num_of_delivery_desc));
}

STATUS APIGetDescriptor(DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,DESC_INPUT_DATA  desc_input, UBYTE* info_buffer,USHORT *info_buffer_length)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDescriptor(desc, table_id, priv_desc, desc_input, info_buffer, info_buffer_length));
}

STATUS APIGetDeviceInfoByXconnection(XCONNECTION xconnection, API_DEVICE_TYPE device_type, API_DEVICE_INFO *device_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDeviceInfoByXconnection(xconnection, device_type, device_info));
}

STATUS APIGetDeviceTemperature(API_DEVICE_TYPE device, API_DEVICE_NUMBER device_number, API_DEVICE_TEMPERATURE *temperature)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDeviceTemperature(device, device_number, temperature));
}

STATUS APIGetDeviceTemperatureState(API_DEVICE_TYPE device_type,DEVICE_NO device_no,TEMP_WARNING_STATES *current_warning_state)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDeviceTemperatureState(device_type, device_no, current_warning_state));
}

STATUS APIGetDiagErrorInfo(DIAG_ERROR_TYPE error_type, DIAG_ERROR_INFO * error_info,UBYTE * size)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDiagErrorInfo(error_type, error_info, size));
}

STATUS APIGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDiagnosticParameter(diagnostic_type, diagnostic_parameter));
}

STATUS APIGetDiagnosticParameterEx(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter,ULONG nw_dev_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDiagnosticParameterEx(diagnostic_type, diagnostic_parameter, nw_dev_type));
}

STATUS APIGetDigitalMuteStatus(BOOLEAN *digital_mute)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDigitalMuteStatus(digital_mute));
}

STATUS APIGetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS *dd_status)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDolbyDigitalEnableStatus(dd_status));
}

STATUS APIGetDolbyDigitalInfo(DIGITAL_AUDIO_OUTPUT_TYPE audio_output , BOOLEAN *dd_decoder_present, DIGITAL_AUDIO_OUTPUT_FORMAT *audio_format, OPMODE_SUPPORT *op_mode_switching)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDolbyDigitalInfo(audio_output, dd_decoder_present, audio_format, op_mode_switching));
}

STATUS APIGetDolbyDigitalSupport(BOOLEAN *dd_decoder_present, IEC958_SUPPORT *iec_958_support, OPMODE_SUPPORT *op_mode_switching)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDolbyDigitalSupport(dd_decoder_present, iec_958_support, op_mode_switching));
}

STATUS APIGetDownloadDiagnostic(DLD_DIAG_TYPE diag_type, DLD_DIAGNOSTIC *dld_diagnostic)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDownloadDiagnostic(diag_type, dld_diagnostic));
}

STATUS APIGetFDCAInfo(FDCA_DATA_IDENTIFIER_TYPE type, SRC_TYPE_FOR_FDCA_INFO src_type, DLD_FDCA_INFO *fdca_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetFDCAInfo(type, src_type, fdca_info));
}

STATUS APIGetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetFrontEndTypes(frontend_type, num_of_frontend_types));
}

STATUS APIHDMICECControl(HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                         BOOLEAN hdmi_cec_control_state)
{
    return (GetInstance<Core_4_0CommonMock>().APIHDMICECControl(
        hdmi_cec_control_type, hdmi_cec_control_state));
}

STATUS APIGetLastPcrAndPts(XCONNECTION xconnection, COMPONENT_TYPE component, APP_PTS *pts, APP_PCR *pcr)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetLastPcrAndPts(xconnection, component, pts, pcr));
}

STATUS APIGetLinkageDescriptorEx(LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info, USHORT start_index, USHORT *num_linkage_desc_info, LINKAGE_DESC_INFO *linkage_desc_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetLinkageDescriptorEx(linkage_desc_req_info, start_index, num_linkage_desc_info, linkage_desc_info));
}

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetLocalNdsCurrentTime(nds_time));
}

STATUS APIGetLocalTimeOffsetSeconds(LONG *seconds)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetLocalTimeOffsetSeconds(seconds));
}

STATUS APIGetMuteStatus(BOOLEAN *mute)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetMuteStatus(mute));
}

STATUS APIGetNITLinkageDescriptor(USHORT network_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len, SERVICE_REF* linkage_service)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNITLinkageDescriptor(network_id, linkage_type, private_data_buffer, private_data_len, linkage_service));
}

STATUS APIGetNoOfContexts(USHORT *max_no_contexts, USHORT *used_no_contexts)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNoOfContexts(max_no_contexts, used_no_contexts));
}

STATUS APIGetNumAVPortVideoModes(AV_OUTPUT_PORT port, USHORT *num_video_modes, BOOLEAN *ready)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNumAVPortVideoModes(port, num_video_modes, ready));
}

STATUS APIGetNumberOfDeliveryDescriptors(USHORT network_id, UBYTE delivery_tag, ULONG *num_descriptors)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNumberOfDeliveryDescriptors(network_id, delivery_tag, num_descriptors));
}

STATUS APIGetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE *num_active_tuners , UBYTE *total_num_tuners  )
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNumberOfTuners(frontend_type, num_active_tuners, total_num_tuners));
}

NW_DEV_TYPE APIGetNWDevType()
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNWDevType());
}

STATUS APIGetOPPVEventPriceInfo(DVB_EVENT_REF *event_reference, EVENT_PRICE_INFO *price_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetOPPVEventPriceInfo(event_reference, price_info));
}

STATUS APIGetOSTime(ULONG *ticks)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetOSTime(ticks));
}

STATUS APIGetPlayerError(ULONG player_handle, ULONG session_handle, USHORT *player_error)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetPlayerError(player_handle, session_handle, player_error));
}

STATUS APIGetPlayerSessionParameter(ULONG player_handle, ULONG session_handle, PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetPlayerSessionParameter(player_handle, session_handle, parameter_type, parameter));
}

STATUS APIGetPlayerStreamStatus(ULONG player_handle, ULONG session_handle, PLAYER_STREAM_STATUS *stream_status)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetPlayerStreamStatus(player_handle, session_handle, stream_status));
}

STATUS APIGetPnPDeviceInfoList(PNP_DEVICE_INFO_EX *pnp_dev_info,USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetPnPDeviceInfoList(pnp_dev_info, num_of_device, bus_type, device_type));
}

STATUS APIGetPosition(ULONG player_handle, ULONG session_handle, ULONG *position)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetPosition(player_handle, session_handle, position));
}

STATUS APIGetProvisionInformation(PROV_INFO_TYPE prov_info_type, PROVISION_INFORMATION  *provision_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetProvisionInformation(prov_info_type, provision_info));
}

STATUS APIGetRandTimeBasedOnSTBIDsha256HashKey(CA_STB_IDENTITY_EX  *ca_stb_identity_ex ,uint32_t  duration,uint32_t *rand)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetRandTimeBasedOnSTBIDsha256HashKey(ca_stb_identity_ex, duration, rand));
}

STATUS APIGetReplacementServiceBATLinkage(USHORT bouquet_id, UBYTE linkage_type, UBYTE* private_data_buffer, USHORT* private_data_len, SERVICE_REF* linkage_service)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetReplacementServiceBATLinkage(bouquet_id, linkage_type, private_data_buffer, private_data_len, linkage_service));
}

STATUS APIGetRfSignalStrengthCapability(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, RF_STRENGTH_CAPABILITY *rf_strength_cap)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetRfSignalStrengthCapability(frontend_type, tuner_no, rf_strength_cap));
}

STATUS APIGetSoftwareDownloadScheduleInfo(ULONG *time_to_start, BOOLEAN *is_available)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetSoftwareDownloadScheduleInfo(time_to_start, is_available));
}

STATUS APIGetSpeed(ULONG player_handle, ULONG session_handle, SHORT *speed_num, USHORT *speed_den)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetSpeed(player_handle, session_handle, speed_num, speed_den));
}

STATUS APIGetStandby(OPERATING_MODES *standby)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetStandby(standby));
}

STATUS APIGetStartupOperatingMode(OPERATING_MODES *operating_mode)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetStartupOperatingMode(operating_mode));
}

STATUS APIGetSTBOperatingMode(OPERATING_MODES *mode)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetSTBOperatingMode(mode));
}

STATUS APIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetSTBProperty(property, max_length, data, actual_length));
}

STATUS APIGetSubtitleInfo(const SERVICE_REF *service_ref, USHORT language_number, ISO639 * language, SUBTITLE_INFO * subtitle_info, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetSubtitleInfo(service_ref, language_number, language, subtitle_info, xconnection));
}

STATUS APIGetTableVersion(const TABLE_TYPE table_type,TABLE_PARAMS *table_params, UBYTE *version_number, XCONNECTION xconn)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetTableVersion(table_type, table_params, version_number, xconn));
}

STATUS APIGetThirdPartySWInfo(ULONG tps_id, THIRD_PARTY_SW_INFO *pswinfo)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetThirdPartySWInfo(tps_id, pswinfo));
}

STATUS APIGetTimeCode(ULONG *timecode)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetTimeCode(timecode));
}

STATUS APIGetTSBufferLevel(XCONNECTION xconnection, ULONG *pbufferlevel)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetTSBufferLevel(xconnection, pbufferlevel));
}

STATUS APIGetTunerSignalQuality(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, SIGNAL_QUALITY_XT *signal_quality)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetTunerSignalQuality(frontend_type, tuner_no, signal_quality));
}

STATUS APIGetTunerStatusEx(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no, TUNER_STATUS *tuner_status)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetTunerStatusEx(frontend_type, tuner_no, tuner_status));
}

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetUtcNdsCurrentTime(nds_time));
}

STATUS APIGetVideoConfig(VIDEO_CONFIG *video_config)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetVideoConfig(video_config));
}

STATUS APIGetVideoOutputGroups(AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetVideoOutputGroups(pVideo_output_groups));
}

STATUS APIGetVideoPlaneEnableStatus(BOOLEAN *video_plane_enabled)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetVideoPlaneEnableStatus(video_plane_enabled));
}

STATUS APIGetVolume(BYTE *left_level,BYTE *right_level)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetVolume(left_level, right_level));
}

STATUS APIGetXconnByType(XCONNECTION *xconnection,  XCONNTYPE xconn_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetXconnByType(xconnection, xconn_type));
}

STATUS APIGetXConnectionByType(XCONNECTION *xconnection, XCONNTYPE conn_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetXConnectionByType(xconnection, conn_type));
}

STATUS APIGetXConnectionType(XCONNECTION xconnection, XCONNTYPE *conn_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetXConnectionType(xconnection, conn_type));
}

STATUS APIInitialiseContext(CONTEXT *context, CONTEXT_ID *context_id)
{
    return (GetInstance<Core_4_0CommonMock>().APIInitialiseContext(context, context_id));
}

STATUS APIInitiateManualDownload(const SW_DWLD_TYPE  dwldtype, const USHORT sw_dwld_version)
{
    return (GetInstance<Core_4_0CommonMock>().APIInitiateManualDownload(dwldtype, sw_dwld_version));
}

STATUS APIInitiateThirdPartySWDld(ULONG tps_id, ULONG device_id)
{
    return (GetInstance<Core_4_0CommonMock>().APIInitiateThirdPartySWDld(tps_id, device_id));
}

STATUS APIInitIvg(UBYTE *szStartUrl)
{
    return (GetInstance<Core_4_0CommonMock>().APIInitIvg(szStartUrl));
}

STATUS APIInterfaceReset(UBYTE *iface_name)
{
    return (GetInstance<Core_4_0CommonMock>().APIInterfaceReset(iface_name));
}

STATUS APIIsPassThroughAudioOnHDMI(BOOLEAN *is_pass_through_audio)
{
    return (GetInstance<Core_4_0CommonMock>().APIIsPassThroughAudioOnHDMI(is_pass_through_audio));
}

STATUS APIIsThirdPartySWDldRequired(ULONG tps_id, ULONG current_version)
{
    return (GetInstance<Core_4_0CommonMock>().APIIsThirdPartySWDldRequired(tps_id, current_version));
}

STATUS APILogAMSInteractiveEvent(ULONG app_id, ULONG provider_id, USHORT event_type, UBYTE *data, USHORT data_length)
{
    return (GetInstance<Core_4_0CommonMock>().APILogAMSInteractiveEvent(app_id, provider_id, event_type, data, data_length));
}

void* APIMalloc(size_t size)
{
    return (GetInstance<Core_4_0CommonMock>().APIMalloc(size));
}

STATUS APIManualTune(DELIVERY_DESC *tuning_data, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIManualTune(tuning_data, xconnection));
}

size_t APIMemsize(void *ptr)
{
    return (GetInstance<Core_4_0CommonMock>().APIMemsize(ptr));
}

STATUS APIMountStoragePartition(UBYTE *mount_path, STORAGE_PARTITIONS_INFO *partition_info, ULONG mount_flag, FS_MOUNT_OPTIONS_INFO *mount_data)
{
    return (GetInstance<Core_4_0CommonMock>().APIMountStoragePartition(mount_path, partition_info, mount_flag, mount_data));
}

STATUS APIMoveOutputVideoWindowXt(UBYTE video_output_group_id, USHORT x, USHORT y, USHORT width, USHORT height,  USHORT steps)
{
    return (GetInstance<Core_4_0CommonMock>().APIMoveOutputVideoWindowXt(video_output_group_id, x, y, width, height, steps));
}

STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    return (GetInstance<Core_4_0CommonMock>().APINdsTimeToAnsiTimeType(nds_time, ansi_time_t));
}

STATUS APINetworkName(UBYTE *name, UBYTE max_size)
{
    return (GetInstance<Core_4_0CommonMock>().APINetworkName(name, max_size));
}

STATUS APINetworkServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref)
{
    return (GetInstance<Core_4_0CommonMock>().APINetworkServiceRef(service_type, service_number, service_ref));
}

STATUS APINotifySystemd(SD_MW_STATE_NOTIFY index)
{
    return (GetInstance<Core_4_0CommonMock>().APINotifySystemd(index));
}

STATUS APINumAudioLangs(const SERVICE_REF *service_ref, USHORT *language_count, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APINumAudioLangs(service_ref, language_count, xconnection));
}

STATUS APINumSubtitleLangs(const SERVICE_REF * service_ref, USHORT * language_count, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APINumSubtitleLangs(service_ref, language_count, xconnection));
}

STATUS APIOfsConfigProxyServer(PROXY_SERVER *proxy_config)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsConfigProxyServer(proxy_config));
}

STATUS APIOfsConfigProxyServerEx(PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEven)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsConfigProxyServerEx(proxy_config, OFSSendClientEven));
}

STATUS APIOfsConfigReturnPath(IP_NETWK_IFACE *netwk_if_config)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsConfigReturnPath(netwk_if_config));
}

STATUS APIOfsConfigReturnPathEx(IP_NETWK_IFACE *netwk_if_config, OFSFNCLBK OFSSendClientEvent)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsConfigReturnPathEx(netwk_if_config, OFSSendClientEvent));
}

STATUS APIOfsConfigUserAgent(const UBYTE *user_agent)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsConfigUserAgent(user_agent));
}

STATUS APIOfsEnableWifiDevice(UBYTE device_number, BOOLEAN select_flag)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsEnableWifiDevice(device_number, select_flag));
}

STATUS APIOfsGetArchiveInformation(OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsGetArchiveInformation(ofs_archive_info_req, archive_obj_info));
}

STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type, UBYTE if_device_no, COMM_LINK_STATE * comm_link_state)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsGetCommLinkState(comm_link_type, if_device_no, comm_link_state));
}

STATUS APIOfsGetObjectAttributes(UBYTE *object_name, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsGetObjectAttributes(object_name, pobjectattr));
}

STATUS APIOfsGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsGetObjectProperty(object_tag, obj_property));
}

STATUS APIOfsObjectClose(OBJ_TAG object_tag)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsObjectClose(object_tag));
}

STATUS APIOfsObjectOpen(const UBYTE *object_name, UBYTE  *open_mode, ULONG size, OBJ_TAG *object_tag)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsObjectOpen(object_name, open_mode, size, object_tag));
}

STATUS APIOfsObjectOpenSync(const UBYTE *object_name, UBYTE  *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsObjectOpenSync(object_name, open_mode, file_base, size, object_tag));
}

STATUS APIOfsObjectReadData(OBJ_TAG object_tag, UBYTE *buffer, ULONG bytes_to_read, BOOLEAN sync_flag, ULONG *bytes_read)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsObjectReadData(object_tag, buffer, bytes_to_read, sync_flag, bytes_read));
}

STATUS APIOfsObjectRemove(const UBYTE *object_name)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsObjectRemove(object_name));
}

STATUS APIOfsObjectSeek(OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsObjectSeek(objtag, whence, poffset));
}

STATUS APIOfsObjectWriteData(OBJ_TAG objtag, const UBYTE *pbuffer, ULONG bytes_to_write, BOOLEAN sync_flag, ULONG *bytes_written)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsObjectWriteData(objtag, pbuffer, bytes_to_write, sync_flag, bytes_written));
}

STATUS APIOfsReadStartUrlTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsReadStartUrlTriggerPayload(tag, ptr, ptr_len));
}

STATUS APIOfsSelectNwDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsSelectNwDevAndPort(dev_type, port_index));
}

STATUS APIPcmPlayerInjectData(PCM_AUDIO_DATA pcm_data)
{
    return (GetInstance<Core_4_0CommonMock>().APIPcmPlayerInjectData(pcm_data));
}

STATUS APIPcmPlayerStopInjectingData()
{
    return (GetInstance<Core_4_0CommonMock>().APIPcmPlayerStopInjectingData());
}

STATUS APIPfEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size)
{
    return (GetInstance<Core_4_0CommonMock>().APIPfEventDescription(dvb_event_ref, event_description, max_size));
}

STATUS APIPfEventName(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_name, UBYTE max_size)
{
    return (GetInstance<Core_4_0CommonMock>().APIPfEventName(dvb_event_ref, event_name, max_size));
}

STATUS APIPingRemoteHost(const BYTE* remote_address, USHORT  timeout, USHORT max_retries, PINGFNCLBK ping_callback_fn, PING_HANDLE *ping_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APIPingRemoteHost(remote_address, timeout, max_retries, ping_callback_fn, ping_handle));
}

STATUS APIPingRemoteHostEx(const BYTE* remote_address, USHORT  timeout, USHORT max_retries, ULONG nw_device_type, PINGFNCLBK ping_callback_fn,  PING_HANDLE *ping_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APIPingRemoteHostEx(remote_address,timeout, max_retries, nw_device_type, ping_callback_fn, ping_handle));
}

STATUS APIPnPGetDevicePartitionType(UBYTE device_number, PNP_PARTITION_TYPE *partition_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIPnPGetDevicePartitionType(device_number, partition_type));
}

PROVISION_STATUS APIProvisionCheckIfProvisionStarting(const uint8_t* app_name, BOOLEAN* prov_starting_immediate)
{
    return (GetInstance<Core_4_0CommonMock>().APIProvisionCheckIfProvisionStarting(app_name, prov_starting_immediate));
}

PROVISION_STATUS APIProvisionGetStatus(const uint8_t* app_name, ottapp_prov_info* ott_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIProvisionGetStatus(app_name, ott_info));
}

void APIProvisionSetOTTAppState(PROVISION_INFO_APP_ID app_id,PROVISION_APP_STATE app_state,uint8_t* app_name)
{
    (GetInstance<Core_4_0CommonMock>().APIProvisionSetOTTAppState(app_id, app_state, app_name));
}

STATUS APIReacquireAudioResources()
{
    return (GetInstance<Core_4_0CommonMock>().APIReacquireAudioResources());
}

STATUS APIReadNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    return (GetInstance<Core_4_0CommonMock>().APIReadNVRAM(nvram_area_type, addr, data_length, data_addr));
}

void* APIRealloc(void *ptr, size_t size)
{
    return (GetInstance<Core_4_0CommonMock>().APIRealloc(ptr, size));
}

STATUS APIRefEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size)
{
    return (GetInstance<Core_4_0CommonMock>().APIRefEventDescription(dvb_event_ref, event_description, max_size));
}

STATUS APIRegisterAlternateFrontEndDeliveryDescriptor(DELIVERY_DESC *delivery_desc)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterAlternateFrontEndDeliveryDescriptor(delivery_desc));
}

STATUS APIRegisterBATPassphrase(UBYTE num_bat_passphrases, BAT_PASSPHRASE *bat_passphrase)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterBATPassphrase(num_bat_passphrases, bat_passphrase));
}

STATUS APIRegisterFont(CORE_FONT *font)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterFont(font));
}

unsigned int APIRegisterForGFXKeyEvents()
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterForGFXKeyEvents());
}

STATUS APIRegisterInterfaceWithIPCServer(MW_INTERFACE_INFO *intf_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterInterfaceWithIPCServer(intf_info));
}

STATUS APIRegisterNITPassphrase(UBYTE num_nit_passphrases, NIT_PASSPHRASE *nit_passphrase)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterNITPassphrase(num_nit_passphrases, nit_passphrase));
}

STATUS APIRegisterRegion(USHORT region)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterRegion(region));
}

STATUS APIRegisterSIMonitoringTS(SERVICE_REF *service_ref, UBYTE num_of_ts, ULONG reserved)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterSIMonitoringTS(service_ref, num_of_ts, reserved));
}

STATUS APIRegisterSubtitleFonts(const SUBTITLE_FONTS *subtitle_fonts, USHORT count)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterSubtitleFonts(subtitle_fonts, count));
}

STATUS APIRegisterTeletextTriplets(const TELETEXT_TRIPLET_DETAILS * teletext_triplet_details, USHORT count)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterTeletextTriplets(teletext_triplet_details, count));
}

STATUS APIReleaseAudioResources()
{
    return (GetInstance<Core_4_0CommonMock>().APIReleaseAudioResources());
}

STATUS APIRequestEventInfo(TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestEventInfo(tag, event_info_req, event_info_res));
}

STATUS APIRequestMinuteTick(BOOLEAN enable)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestMinuteTick(enable));
}

STATUS APIRequestNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestNVRAM(nvram_area_type, number_bytes));
}

STATUS APIRequestOffscreenArea(const OSDAREA *area, TAG *area_tag)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestOffscreenArea(area, area_tag));
}

STATUS APIRequestOSDArea(const OSDAREA *area, TAG *area_tag)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestOSDArea(area, area_tag));
}

STATUS APIRequestSecondTick(BOOLEAN enable)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestSecondTick(enable));
}

STATUS APIRequestSignalQualityEvents(BOOLEAN enable, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestSignalQualityEvents(enable, xconnection));
}

STATUS APIRequestSignalQualityEventsXt(BOOLEAN state, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestSignalQualityEventsXt(state, xconnection));
}

STATUS APIResetFrontEndInfoBySourceConnectionType(SOURCE_CONNECTION_TYPE source_connection)
{
    return (GetInstance<Core_4_0CommonMock>().APIResetFrontEndInfoBySourceConnectionType(source_connection));
}

void APIResetSTB()
{
    GetInstance<Core_4_0CommonMock>().APIResetSTB();
}

STATUS APISchEventDescription(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search)
{
    return (GetInstance<Core_4_0CommonMock>().APISchEventDescription(dvb_event_ref, date_time, event_description, max_size, time_search));
}

STATUS APISchEventServiceGroup(SERVICE_REF *service_reference, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event, UBYTE *num_events, BOOLEAN use_on_demand_requests)
{
    return (GetInstance<Core_4_0CommonMock>().APISchEventServiceGroup(service_reference, present_following, max_size, grid_event, num_events, use_on_demand_requests));
}

STATUS APISchGetContentIdentifier(USHORT event_id, SERVICE_REF service_ref, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier)
{
    return (GetInstance<Core_4_0CommonMock>().APISchGetContentIdentifier(event_id, service_ref, content_identifier_type, content_identifier));
}

STATUS APISchGetEventInfoByRefEventNum(const SERVICE_REF *nvod_ref, USHORT ref_event_number, BOOLEAN short_form_flag, NVOD_GENRE_REF_EVENT *p_event)
{
    return (GetInstance<Core_4_0CommonMock>().APISchGetEventInfoByRefEventNum(nvod_ref, ref_event_number, short_form_flag, p_event));
}

STATUS APISchNumRefEvent(const SERVICE_REF *nvod_ref, USHORT *p_count)
{
    return (GetInstance<Core_4_0CommonMock>().APISchNumRefEvent(nvod_ref, p_count));
}

STATUS APISchNumTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT *p_count)
{
    return (GetInstance<Core_4_0CommonMock>().APISchNumTimeShiftEvent(dvb_event_ref, p_count));
}

STATUS APISchTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref, USHORT ts_event_number, NVOD_TIME_SHIFT_EVENT *p_event)
{
    return (GetInstance<Core_4_0CommonMock>().APISchTimeShiftEvent(dvb_event_ref, ts_event_number, p_event));
}

STATUS APISelectComponent(const SERVICE_REF *service_ref, UBYTE component_tag, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APISelectComponent(service_ref, component_tag, xconnection));
}

STATUS APISelectOverrideLanguageEx(XCONNECTION xconn, ISO639 *language, COMPONENT_OVERRIDE_SELECTION_INFO *info)
{
    return (GetInstance<Core_4_0CommonMock>().APISelectOverrideLanguageEx(xconn, language, info));
}

STATUS APISelectOverrideLanguageInAdvanceEx(XCONNECTION xconnection, COMPONENT_OVERRIDE_SELECTION_INFO *info, ISO639 *language, SUBTITLE_INFO * subtitle_info, XCONNTYPE next_xconn_type)
{
    return (GetInstance<Core_4_0CommonMock>().APISelectOverrideLanguageInAdvanceEx(xconnection, info, language, subtitle_info, next_xconn_type));
}

STATUS APISendMsgToClient(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
    return (GetInstance<Core_4_0CommonMock>().APISendMsgToClient(client, msg, msg_type));
}

STATUS APISendSelfEvent(ULONG event, void *payload, int payload_length)
{
    return (GetInstance<Core_4_0CommonMock>().APISendSelfEvent(event, payload, payload_length));
}

STATUS APIServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIServiceInfo(service_ref, service_info));
}

STATUS APIServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    return (GetInstance<Core_4_0CommonMock>().APIServiceName(service_ref, name, max_size));
}

STATUS APIServiceProvider(const SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size)
{
    return (GetInstance<Core_4_0CommonMock>().APIServiceProvider(service_ref, provider, max_size));
}

STATUS APIServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref)
{
    return (GetInstance<Core_4_0CommonMock>().APIServiceRef(service_type, service_number, service_ref));
}

STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table)
{
    return (GetInstance<Core_4_0CommonMock>().APIServiceRefToPseudoCh(service_ref, ch_no, table));
}

STATUS APIServiceType(const SERVICE_REF *service_ref, UBYTE *service_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIServiceType(service_ref, service_type));
}

STATUS APISet22KHzTone(const BOOLEAN b22KHzflag)
{
    return (GetInstance<Core_4_0CommonMock>().APISet22KHzTone(b22KHzflag));
}

STATUS APISet525LineCompStd(VIDEO_STANDARDS std)
{
    return (GetInstance<Core_4_0CommonMock>().APISet525LineCompStd(std));
}

STATUS APISet625LineCompStd(VIDEO_STANDARDS std)
{
    return (GetInstance<Core_4_0CommonMock>().APISet625LineCompStd(std));
}

STATUS APISetActiveIRUnit(UBYTE ir_unit)
{
    return (GetInstance<Core_4_0CommonMock>().APISetActiveIRUnit(ir_unit));
}

STATUS APISetAlarmCall(ULONG ticks)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAlarmCall(ticks));
}

STATUS APISetAlternateLangCode(ALTERNATE_LANG_CODES *alt_lang_codes)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAlternateLangCode(alt_lang_codes));
}

STATUS APISetAppExclusiveArea(OSD_WINDOW *app_exclusive_area)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAppExclusiveArea(app_exclusive_area));
}

STATUS APISetAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAreaPalette(area_tag, palette));
}

STATUS APISetAspectRatioAndDisplayFormat(UBYTE video_out_group_id, DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio, DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAspectRatioAndDisplayFormat(video_out_group_id, df_type, aspect_ratio, display_format, override_type));
}

STATUS APISetAudioPreference(AUDIO_PREFERENCE aud_preference)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAudioPreference(aud_preference));
}

STATUS APISetAudioPreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAudioPreferenceLanguage(preference, lang));
}

STATUS APISetAudioRouting(AUDIO_ROUTING ar)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAudioRouting(ar));
}

STATUS APISetAVPortPrefVideoModes(AV_OUTPUT_PORT port, USHORT num_video_modes, const VIDEO_MODE *user_video_modes)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAVPortPrefVideoModes(port, num_video_modes, user_video_modes));
}

STATUS APISetAVPortResolution(AV_OUTPUT_PORT port, VIDEO_MODE mode)
{
    return (GetInstance<Core_4_0CommonMock>().APISetAVPortResolution(port, mode));
}

STATUS APISetBackground(OSDYUVCOLOUR *colour_p)
{
    return (GetInstance<Core_4_0CommonMock>().APISetBackground(colour_p));
}

STATUS APISetCaModemConfigure(MODEM_PARAMS *configuration,    TELEPHONE_NUMBERS *phone_nos)
{
    return (GetInstance<Core_4_0CommonMock>().APISetCaModemConfigure(configuration, phone_nos));
}

STATUS APISetCompositeVideoOutput(CHANNEL_MODE channel_mode, UBYTE channel_number)
{
    return (GetInstance<Core_4_0CommonMock>().APISetCompositeVideoOutput(channel_mode, channel_number));
}

STATUS APISetConfigLNBEx(UBYTE lnb_number, LNB_CONFIG_EX lnb_config_ex)
{
    return (GetInstance<Core_4_0CommonMock>().APISetConfigLNBEx(lnb_number, lnb_config_ex));
}

STATUS APISetConstrainedImageSize(AV_OUTPUT_PORT port, USHORT horizontal, USHORT vertical)
{
    return (GetInstance<Core_4_0CommonMock>().APISetConstrainedImageSize(port, horizontal, vertical));
}

STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    return (GetInstance<Core_4_0CommonMock>().APISetCoreConfigParam(param, config_data));
}

STATUS APISetCountryAndRegion(COUNTRY_CODE country, UBYTE region)
{
    return (GetInstance<Core_4_0CommonMock>().APISetCountryAndRegion(country, region));
}

STATUS APISetDefaultFreezeFrameMode(VIDEO_STOP_MODES mode)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDefaultFreezeFrameMode(mode));
}

STATUS APISetDefaultVolume(BYTE left_level,BYTE right_level)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDefaultVolume(left_level, right_level));
}

STATUS APISetDefLineStandard(DEF_LINE_STD def_standard)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDefLineStandard(def_standard));
}

STATUS APISetDeliveryType(DELIVERY_DESC *default_params,void *info)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDeliveryType(default_params, info));
}

STATUS APISetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDigitalAudioDelay(output, audio_delay));
}

STATUS APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_OUTPUT_TYPE audio_output ,DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDigitalAudioOutputPreference(audio_output, audio_preference));
}

STATUS APISetDigitalMuteStatus(BOOLEAN digital_mute)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDigitalMuteStatus(digital_mute));
}

STATUS APISetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_mode)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDiSEqCSwitchMode(diseqc_mode));
}

STATUS APISetDisplayType(TV_ASPECT_RATIOS display_type)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDisplayType(display_type));
}

STATUS APISetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDolbyDigitalEnableStatus(dd_status));
}

STATUS APISetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE dd_opmode)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDolbyDigitalOperationalMode(dd_opmode));
}

STATUS APISetDownloadWiFiParameters(WIFI_PARAMS *wifi_params)
{
    return (GetInstance<Core_4_0CommonMock>().APISetDownloadWiFiParameters(wifi_params));
}

STATUS APISetEEDIDPreference(UBYTE  mode)
{
    return (GetInstance<Core_4_0CommonMock>().APISetEEDIDPreference(mode));
}

STATUS APISetEmailIndicator(BOOLEAN on_off)
{
    return (GetInstance<Core_4_0CommonMock>().APISetEmailIndicator(on_off));
}

STATUS APISetEventCallback(FP_SEND_CORE_EVENT_TO_APPLICATION fpEventCallbackFunction)
{
    return (GetInstance<Core_4_0CommonMock>().APISetEventCallback(fpEventCallbackFunction));
}

STATUS APISetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE num_of_frontend_types)
{
    return (GetInstance<Core_4_0CommonMock>().APISetFrontEndTypes(frontend_type, num_of_frontend_types));
}

STATUS APISetFrontPanelIndicator(UBYTE indicator, BOOLEAN on)
{
    return (GetInstance<Core_4_0CommonMock>().APISetFrontPanelIndicator(indicator, on));
}

void APISetHDCPCopyProtection(XCONNECTION xconnection, BOOLEAN enable_hdcp)
{
    (GetInstance<Core_4_0CommonMock>().APISetHDCPCopyProtection(xconnection, enable_hdcp));
}

STATUS APISetInputVideoWindowXt(UBYTE video_out_group_id, USHORT horz_ratio, USHORT vert_ratio, USHORT width_ratio, USHORT height_ratio)
{
    return (GetInstance<Core_4_0CommonMock>().APISetInputVideoWindowXt(video_out_group_id, horz_ratio, vert_ratio, width_ratio, height_ratio));
}

STATUS APISetKeyRepeatPeriod(UBYTE hold_time, UBYTE repeat_period)
{
    return (GetInstance<Core_4_0CommonMock>().APISetKeyRepeatPeriod(hold_time, repeat_period));
}

STATUS APISetLanguageTable(const UBYTE *const table[], const ISO639 *lang, USHORT len)
{
    return (GetInstance<Core_4_0CommonMock>().APISetLanguageTable(table, lang, len));
}

STATUS APISetLineStandard(BOOLEAN allow_625, BOOLEAN allow_525)
{
    return (GetInstance<Core_4_0CommonMock>().APISetLineStandard(allow_625, allow_525));
}

STATUS APISetLNBPower(UBYTE lnb_no, BOOLEAN lnb_power, POLARISATION_MODES polarisation_mode)
{
    return (GetInstance<Core_4_0CommonMock>().APISetLNBPower(lnb_no, lnb_power, polarisation_mode));
}

STATUS APISetLocalTimeOffsetSeconds(LONG seconds)
{
    return (GetInstance<Core_4_0CommonMock>().APISetLocalTimeOffsetSeconds(seconds));
}

STATUS APISetMarkerEvent(ULONG marker)
{
    return (GetInstance<Core_4_0CommonMock>().APISetMarkerEvent(marker));
}

STATUS APISetMuteStatus(BOOLEAN mute)
{
    return (GetInstance<Core_4_0CommonMock>().APISetMuteStatus(mute));
}

STATUS APISetNetworkId(USHORT network_id)
{
    return (GetInstance<Core_4_0CommonMock>().APISetNetworkId(network_id));
}

STATUS APISetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type)
{
    return (GetInstance<Core_4_0CommonMock>().APISetNetworkParameters(net_params, interface_type));
}

STATUS APISetNetworkSearchConfiguration(NETWORK_SEARCH_CONFIG *config)
{
    return (GetInstance<Core_4_0CommonMock>().APISetNetworkSearchConfiguration(config));
}

STATUS APISetNetworkSearchTable(const USHORT table_entries, const DELIVERY_DESC *search_table)
{
    return (GetInstance<Core_4_0CommonMock>().APISetNetworkSearchTable(table_entries, search_table));
}

STATUS APISetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE num_of_tuners)
{
    return (GetInstance<Core_4_0CommonMock>().APISetNumberOfTuners(frontend_type, num_of_tuners));
}

STATUS APISetOSDLanguage(const ISO639 *lang)
{
    return (GetInstance<Core_4_0CommonMock>().APISetOSDLanguage(lang));
}

STATUS APISetOutputVideoWindowXt(UBYTE video_out_group_id, USHORT x, USHORT y, USHORT width, USHORT height)
{
    return (GetInstance<Core_4_0CommonMock>().APISetOutputVideoWindowXt(video_out_group_id, x, y, width, height));
}

STATUS APISetPlayerSessionParameter(ULONG player_handle, ULONG session_handle, PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter)
{
    return (GetInstance<Core_4_0CommonMock>().APISetPlayerSessionParameter(player_handle, session_handle, parameter_type, parameter));
}

STATUS APISetPosition(ULONG player_handle, ULONG session_handle, ULONG offset, UBYTE whence)
{
    return (GetInstance<Core_4_0CommonMock>().APISetPosition(player_handle, session_handle, offset, whence));
}

STATUS APISetProvisionInformation(PROV_INFO_TYPE prov_info_type, PROVISION_INFORMATION  *provision_info)
{
    return (GetInstance<Core_4_0CommonMock>().APISetProvisionInformation(prov_info_type, provision_info));
}

STATUS APISetSatCRUserBandConfigType(ULONG ub_set_used)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSatCRUserBandConfigType(ub_set_used));
}

STATUS APISetSatCRUserBandInfoEx(SATCR_USERBAND_INFO *satcr_ub_info, USHORT network_id)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSatCRUserBandInfoEx(satcr_ub_info, network_id));
}

STATUS APISetScartPin8(SCART_PIN8_LEVELS vcr_pin8_level, SCART_PIN8_LEVELS tv_pin8_level)
{
    return (GetInstance<Core_4_0CommonMock>().APISetScartPin8(vcr_pin8_level, tv_pin8_level));
}

STATUS APISetScartVideoFormat(SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format)
{
    return (GetInstance<Core_4_0CommonMock>().APISetScartVideoFormat(vcr_video_format, tv_video_format));
}

STATUS APISetScreenOffset(SHORT horizontal, SHORT vertical)
{
    return (GetInstance<Core_4_0CommonMock>().APISetScreenOffset(horizontal, vertical));
}

STATUS APISetSiCountryCode(COUNTRY_CODE country)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSiCountryCode(country));
}

STATUS APISetSiDefaultLang(ISO639 language)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSiDefaultLang(language));
}

STATUS APISetSiLang(ISO639 language)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSiLang(language));
}

STATUS APISetSntpConfig(SNTPC_CONFIG *server_details)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSntpConfig(server_details));
}

STATUS APISetSpeed(ULONG player_handle, ULONG session_handle, SHORT speed_numerator, USHORT speed_denominator, ULONG position)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSpeed(player_handle, session_handle, speed_numerator, speed_denominator, position));
}

STATUS APISetSTBOperatingMode(OPERATING_MODES mode, ULONG timer)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSTBOperatingMode(mode, timer));
}

STATUS APISetSubtitleFont(const FONT *font)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSubtitleFont(font));
}

STATUS APISetSubtitlePreferenceLanguageEx(LANG_PREF preference, ISO639 * lang, XCONNECTION xconnection, SUBTITLE_INFO * subtitle_info)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSubtitlePreferenceLanguageEx(preference, lang, xconnection, subtitle_info));
}

STATUS APISetSubtitleTypePreference(SUBTITLE_TYPE_PREF subtitle_type)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSubtitleTypePreference(subtitle_type));
}

STATUS APISetSubtitleUserPref(SUBTITLE_USER_PREF sub_user_pref, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APISetSubtitleUserPref(sub_user_pref, xconnection));
}

STATUS APISetTablePID(TABLE_TYPE table_type, USHORT pid)
{
    return (GetInstance<Core_4_0CommonMock>().APISetTablePID(table_type, pid));
}

STATUS APISetTSBufferInputThreshold(XCONNECTION xconnection, ULONG high_threshold, ULONG low_threshold)
{
    return (GetInstance<Core_4_0CommonMock>().APISetTSBufferInputThreshold(xconnection, high_threshold, low_threshold));
}

STATUS APISetTimerCallback(ULONG delay, TAG user_data, API_TIMER_CALLBACK timer_callback, ULONG *timer_id)
{
    return (GetInstance<Core_4_0CommonMock>().APISetTimerCallback(delay, user_data, timer_callback, timer_id));
}

STATUS APISetVolume(BYTE left_level,BYTE right_level)
{
    return (GetInstance<Core_4_0CommonMock>().APISetVolume(left_level, right_level));
}

STATUS APIShowArea(TAG area_tag, BOOLEAN show)
{
    return (GetInstance<Core_4_0CommonMock>().APIShowArea(area_tag, show));
}


STATUS APISprintf(UBYTE charset, UBYTE *dest, const UBYTE *format, ...)
{
    va_list va;
    va_start(va, format);
    STATUS ret = GetInstance<Core_4_0CommonMock>().APISprintf(charset, dest, format, va);
    va_end(va);
    return ret;
}

STATUS APIStartPlay(ULONG player_handle, ULONG session_handle, GENERIC_EVENT_REF ev_ref, UBYTE *contentLocation, USHORT contentLocation_len,   ULONG start_position, ULONG stop_position, SHORT speed_num, USHORT speed_den, PLAY_PARAMS *play_params)
{
    return (GetInstance<Core_4_0CommonMock>().APIStartPlay(player_handle, session_handle, ev_ref, contentLocation, contentLocation_len, start_position, stop_position, speed_num, speed_den, play_params));
}

STATUS APIStartPlayerSession(ULONG player_handle, ULONG session_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APIStartPlayerSession(player_handle, session_handle));
}

STATUS APIStartTuningMonitoring(const TUNING_MONITORING_INFO* tuning_mon_info, XCONNECTION* xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIStartTuningMonitoring(tuning_mon_info, xconnection));
}

STATUS APIStartVideoDecoding(XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIStartVideoDecoding(xconnection));
}

STATUS APIStopPlay(ULONG player_handle, ULONG session_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APIStopPlay(player_handle, session_handle));
}

STATUS APIStopVideoDecoding(VIDEO_STOP_MODES mode, XCONNECTION xconnection)
{
    return (GetInstance<Core_4_0CommonMock>().APIStopVideoDecoding(mode, xconnection));
}

STATUS APIStoreDiagErrorInfo(DIAG_ERROR_TYPE error_type, DIAG_ERROR_INFO * error_info, UBYTE size)
{
    return (GetInstance<Core_4_0CommonMock>().APIStoreDiagErrorInfo(error_type, error_info, size));
}

STATUS APIStrCat(UBYTE *dest, const UBYTE *src)
{
    return (GetInstance<Core_4_0CommonMock>().APIStrCat(dest, src));
}

STATUS APIStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same)
{
    return (GetInstance<Core_4_0CommonMock>().APIStrCmp(string1, string2, same));
}

STATUS APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    return (GetInstance<Core_4_0CommonMock>().APIStrCpy(dest, src));
}

STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    return (GetInstance<Core_4_0CommonMock>().APIStrnCpy(dest, src, count));
}

STATUS APIStrLen(const UBYTE *string, USHORT *length)
{
    return (GetInstance<Core_4_0CommonMock>().APIStrLen(string, length));
}

STATUS APISwapContextComponents(CONTEXT_ID context_a, CONTEXT_ID context_b)
{
    return (GetInstance<Core_4_0CommonMock>().APISwapContextComponents(context_a, context_b));
}

STATUS APITriggerStreamRefresh(COMPONENT_TYPE component_type)
{
    return (GetInstance<Core_4_0CommonMock>().APITriggerStreamRefresh(component_type));
}

unsigned int APIUnRegisterGXFKeyEvents()
{
    return (GetInstance<Core_4_0CommonMock>().APIUnRegisterGXFKeyEvents());
}

STATUS APIUpdateAudioEncodingFormat(ULONG encoding_format)
{
    return (GetInstance<Core_4_0CommonMock>().APIUpdateAudioEncodingFormat(encoding_format));
}

STATUS APIUpdateContext(CONTEXT_ID context_id, CONTEXT *context, ULONG context_type_mask)
{
    return (GetInstance<Core_4_0CommonMock>().APIUpdateContext(context_id, context, context_type_mask));
}

STATUS APIUpdateHDMIHotplugStatus(BOOLEAN hotplug_status)
{
    return (GetInstance<Core_4_0CommonMock>().APIUpdateHDMIHotplugStatus(hotplug_status));
}

STATUS APIUpdateSoftwareDownloadInfo(SW_DWLD_ACTION action, void * p_action_data)
{
    return (GetInstance<Core_4_0CommonMock>().APIUpdateSoftwareDownloadInfo(action, p_action_data));
}

STATUS APIWifiGetParam(UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param)
{
    return (GetInstance<Core_4_0CommonMock>().APIWifiGetParam(device_number, get_param_type, get_param));
}

STATUS APIWifiPerformOperation(UBYTE device_number, WIFI_OPERATION_TYPE operation_type, WIFI_OPERATION_PARAM *operation_param)
{
    return (GetInstance<Core_4_0CommonMock>().APIWifiPerformOperation(device_number, operation_type, operation_param));
}

STATUS APIWifiSetParam(UBYTE device_number, WIFI_SET_PARAM_TYPE set_param_type, WIFI_SET_PARAM *set_param)
{
    return (GetInstance<Core_4_0CommonMock>().APIWifiSetParam(device_number, set_param_type, set_param));
}

STATUS APIWriteNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr)
{
    return (GetInstance<Core_4_0CommonMock>().APIWriteNVRAM(nvram_area_type, addr, data_length, data_addr));
}

STATUS APIXLocatorEventMake(XBOOL valid_event_id, const DVB_EVENT_REF *p_dvb_event_ref, XLOCATOR_EVENT *p_xloc_event)
{
    return (GetInstance<Core_4_0CommonMock>().APIXLocatorEventMake(valid_event_id, p_dvb_event_ref, p_xloc_event));
}

STATUS APIXSwitchSystemModeApp()
{
    return (GetInstance<Core_4_0CommonMock>().APIXSwitchSystemModeApp());
}

STATUS APIXSwitchSystemModeExternal()
{
    return (GetInstance<Core_4_0CommonMock>().APIXSwitchSystemModeExternal());
}

STATUS APIDisableAllEitServices(TABLE_TYPE table)
{
    return (GetInstance<Core_4_0CommonMock>().APIDisableAllEitServices(table));
}

/* Mock Function Implementation for Schedule Order Management */
STATUS APICommenceScheduleOrder()
{
    return (GetInstance<Core_4_0CommonMock>().APICommenceScheduleOrder());
}

STATUS APIFinishScheduleOrder()
{
    return (GetInstance<Core_4_0CommonMock>().APIFinishScheduleOrder());
}

STATUS APISetTableTimeOut(TABLE_TYPE table_type, BOOLEAN Other, USHORT timeout)
{
    return (GetInstance<Core_4_0CommonMock>().APISetTableTimeOut(table_type, Other, timeout));
}

STATUS APIGetTableTimeOut(TABLE_TYPE table_type, BOOLEAN Other, USHORT *timeout)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetTableTimeOut(table_type, Other, timeout));
}

STATUS APICancelEventRequest(ULONG flag, TAG tag)
{
    return (GetInstance<Core_4_0CommonMock>().APICancelEventRequest(flag, tag));
}

/* Mock Function Implementation for TOT Offset Management */
STATUS APISetTOTOffsetReceivedFromGatway(COUNTRY_CODE country, UBYTE region, LONG totOffset)
{
    return (GetInstance<Core_4_0CommonMock>().APISetTOTOffsetReceivedFromGatway(country, region, totOffset));
}

/* Mock Function Implementation for SKEVTB Table Acquisition */
STATUS APIEnableSKEVTBTableAcquisition(TABLE_TYPE table)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnableSKEVTBTableAcquisition(table));
}

STATUS APIDisableSKEVTBTableAcquisition(TABLE_TYPE table)
{
    return (GetInstance<Core_4_0CommonMock>().APIDisableSKEVTBTableAcquisition(table));
}

STATUS APISetBDLServicesForSKEVTBAcquisition(const SERVICE_REF *service_ref, USHORT num_bdl_services)
{
    return (GetInstance<Core_4_0CommonMock>().APISetBDLServicesForSKEVTBAcquisition(service_ref, num_bdl_services));
}

/* Mock Function Implementation for SI Update Notification */
STATUS APIRegisterSIUpdateNotification(TABLE_TYPE si_table_type, TID_EXTENSIONS tid_extensions, XCONNECTION_HANDLE xconnection, NotifySIAvailableCallback notifySIAvailableCallback)
{
    return (GetInstance<Core_4_0CommonMock>().APIRegisterSIUpdateNotification(si_table_type, tid_extensions, xconnection, notifySIAvailableCallback));
}

STATUS APIUnRegisterSIUpdateNotification(TABLE_TYPE table_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIUnRegisterSIUpdateNotification(table_type));
}

STATUS CU_CreateContentIdentifier(CU_CONTENT_SOURCE source, CU_CONTENT_TYPE type, void *content_data, unsigned char *content_identifier, unsigned long buffer_length)
{
    return (GetInstance<Core_4_0CommonMock>().CU_CreateContentIdentifier(source, type, content_data, content_identifier, buffer_length));
}

#ifdef ENABLE_LP64_SUPPORT
STATUS CU_ReleaseContentIdReference(UBYTE *content_identifier, CU_RELEASE_CONTENT_REF_TYPE content_data_type)
{
    return (GetInstance<Core_4_0CommonMock>().CU_ReleaseContentIdReference(content_identifier, content_data_type));
}
#endif

STATUS CU_GetContentType(unsigned char *content_identifier, CU_CONTENT_TYPE *type)
{
    return (GetInstance<Core_4_0CommonMock>().CU_GetContentType(content_identifier, type));
}

STATUS CU_GetContentSource(unsigned char *content_identifier, CU_CONTENT_SOURCE *source)
{
    return (GetInstance<Core_4_0CommonMock>().CU_GetContentSource(content_identifier, source));
}

STATUS CU_GetContentReference(unsigned char *content_identifier, CU_GET_CONTENT_REF_TYPE content_data_type, void *content_data, unsigned long buffer_length)
{
    return (GetInstance<Core_4_0CommonMock>().CU_GetContentReference(content_identifier, content_data_type, content_data, buffer_length));
}

void CoreDebugLog(ULONG severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{
    va_list args;
    va_start(args, msg);
    GetInstance<Core_4_0CommonMock>().CoreDebugLog(severity, szFilename, nLine, fun_name, msg, args);
    va_end(args);
}



STATUS APIResizeNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().APIResizeNVRAM(nvram_area_type, number_bytes));
}


#ifdef ENABLE_NVM_DEBUG_PROFILE
STATUS APIReadNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE *field_name)
{
    return (GetInstance<Core_4_0CommonMock>().APIReadNVRAM_Debug(nvram_area_type, addr, data_length, data_addr, field_name));
}

STATUS APIWriteNVRAM_Debug(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT data_length, void *data_addr, const UBYTE *field_name)
{
    return (GetInstance<Core_4_0CommonMock>().APIWriteNVRAM_Debug(nvram_area_type, addr, data_length, data_addr, field_name));
}
#endif

ULONG APICalculateNVRAMAreaChecksum(NVRAM_AREA_TYPE nvram_area_type)
{
    return (GetInstance<Core_4_0CommonMock>().APICalculateNVRAMAreaChecksum(nvram_area_type));
}

ULONG APICalculateNVRAMBlockChecksum(NVRAM_AREA_TYPE nvram_area_type, USHORT addr, USHORT length)
{
    return (GetInstance<Core_4_0CommonMock>().APICalculateNVRAMBlockChecksum(nvram_area_type, addr, length));
}

STATUS APIGetNVRAMSize(NVRAM_AREA_TYPE area_type, USHORT *size)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNVRAMSize(area_type, size));
}

STATUS APIRequestNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestNVRAMEx(nvram_area_type, number_bytes));
}

STATUS APIReadNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    return (GetInstance<Core_4_0CommonMock>().APIReadNVRAMEx(nvram_area_type, addr, data_length, data_addr));
}

STATUS APIWriteNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    return (GetInstance<Core_4_0CommonMock>().APIWriteNVRAMEx(nvram_area_type, addr, data_length, data_addr));
}

STATUS APIResizeNVRAMEx(NVRAM_AREA_TYPE nvram_area_type, ULONG number_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().APIResizeNVRAMEx(nvram_area_type, number_bytes));
}

ULONG APICalculateNVRAMAreaChecksumEx(NVRAM_AREA_TYPE nvram_area_type)
{
    return (GetInstance<Core_4_0CommonMock>().APICalculateNVRAMAreaChecksumEx(nvram_area_type));
}

ULONG APICalculateNVRAMBlockChecksumEx(NVRAM_AREA_TYPE nvram_area_type, ULONG addr, ULONG length)
{
    return (GetInstance<Core_4_0CommonMock>().APICalculateNVRAMBlockChecksumEx(nvram_area_type, addr, length));
}

STATUS APIGetNVRAMSizeEx(NVRAM_AREA_TYPE area_type, ULONG *size)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNVRAMSizeEx(area_type, size));
}

STATUS APIGetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type, BOOLEAN *corruption_status)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetNvmManagerCorruptionStatus(area_type, corruption_status));
}

STATUS APIResetNvmManagerCorruptionStatus(NVRAM_AREA_TYPE area_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIResetNvmManagerCorruptionStatus(area_type));
}

STATUS APIEnquireAudioPreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireAudioPreferenceLanguage(preference, lang));
}

STATUS APIEnquireSubtitlePreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    return (GetInstance<Core_4_0CommonMock>().APIEnquireSubtitlePreferenceLanguage(preference, lang));
}

STATUS APIGet525LineCompStd(VIDEO_STANDARDS *std)
{
    return (GetInstance<Core_4_0CommonMock>().APIGet525LineCompStd(std));
}

STATUS APIGet625LineCompStd(VIDEO_STANDARDS *std)
{
    return (GetInstance<Core_4_0CommonMock>().APIGet625LineCompStd(std));
}

STATUS APIGetAudioPreference(AUDIO_PREFERENCE *aud_preference)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetAudioPreference(aud_preference));
}

STATUS APIGetCompositeVideoOutput(CHANNEL_MODE *mode, UBYTE *ch)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetCompositeVideoOutput(mode, ch));
}

STATUS APIGetDefaultFreezeFrameMode(VIDEO_STOP_MODES *mode)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDefaultFreezeFrameMode(mode));
}

STATUS APIGetDefaultVolume(BYTE *left_level, BYTE *right_level)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDefaultVolume(left_level, right_level));
}

STATUS APIGetDefLineStandard(DEF_LINE_STD *def_standard)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDefLineStandard(def_standard));
}

STATUS APIGetDisplayType(TV_ASPECT_RATIOS *display_type)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetDisplayType(display_type));
}

STATUS APIGetLineStandard(BOOLEAN *allowed_625, BOOLEAN *allowed_525)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetLineStandard(allowed_625, allowed_525));
}

/* Mock Function Implementation - Bit Processing/Section Retrieval */
UBYTE RetrieveByteFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
    return (GetInstance<Core_4_0CommonMock>().RetrieveByteFromSection(inbytes, bits_processed));
}

USHORT RetrieveShortFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
    return (GetInstance<Core_4_0CommonMock>().RetrieveShortFromSection(inbytes, bits_processed));
}

/* Mock Function Implementation - Provision Management */
PROVISION_STATUS PROVISION_ManualTrigger(uint8_t* app_name)
{
    return (GetInstance<Core_4_0CommonMock>().PROVISION_ManualTrigger(app_name));
}

void Provision_RegisterClient(uint8_t* client_name, PROVSTAT_NOTIFICATION_CB call_back)
{
    GetInstance<Core_4_0CommonMock>().Provision_RegisterClient(client_name, call_back);
}

/* Mock Function Implementation - RCS ID Retrieval */
char* GetMHCoreiEngineRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreiEngineRcsId());
}

char* GetMHCoreVMEngineRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreVMEngineRcsId());
}

char* GetMHCoreBrowserRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreBrowserRcsId());
}

char* GetMHCoreAppmgrRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreAppmgrRcsId());
}

char* GetMHCoreApplicationRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreApplicationRcsId());
}

char* GetMHCoreAppEngineRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreAppEngineRcsId());
}

char* GetMHCoreRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreRcsId());
}

char* GetReceiverSwVersion()
{
    return (GetInstance<Core_4_0CommonMock>().GetReceiverSwVersion());
}

char* GetMHCoreGraphicsInfrRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreGraphicsInfrRcsId());
}

char* GetMHCoreXtvserRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreXtvserRcsId());
}

/* GetMHCoreEPGEngineRcsId is provided by the real epgengver.c in the
 * epgengine L2 target (PR #1784) -- excluded here via
 * -DEPGENGINE_PROVIDES_REAL_VERSION_GETTERS to avoid a "multiple
 * definition" linker error. */
#ifndef EPGENGINE_PROVIDES_REAL_VERSION_GETTERS
char* GetMHCoreEPGEngineRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMHCoreEPGEngineRcsId());
}
#endif

char* GetMhcAcmRcsId()
{
    return (GetInstance<Core_4_0CommonMock>().GetMhcAcmRcsId());
}

/* Mock Function Implementation - PF Event Enquiry */
STATUS APIPfCommenceEventPFEnquiry()
{
    return (GetInstance<Core_4_0CommonMock>().APIPfCommenceEventPFEnquiry());
}

STATUS APIPfFinishEventPFEnquiry()
{
    return (GetInstance<Core_4_0CommonMock>().APIPfFinishEventPFEnquiry());
}

STATUS APIPfEvent(const SERVICE_REF *service_ref, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *event_id)
{
    return (GetInstance<Core_4_0CommonMock>().APIPfEvent(service_ref, present_following, nds_time, duration, event_id));
}

STATUS APIPfEventRating(const DVB_EVENT_REF *dvb_event_ref, UBYTE *parental_rating)
{
    return (GetInstance<Core_4_0CommonMock>().APIPfEventRating(dvb_event_ref, parental_rating));
}

STATUS APIPfEventContent(const DVB_EVENT_REF *dvb_event_ref, UBYTE *content, UBYTE *user)
{
    return (GetInstance<Core_4_0CommonMock>().APIPfEventContent(dvb_event_ref, content, user));
}

/* Mock Function Implementation - Schedule Grid Window Events */
STATUS APISchGridWindowEventsRequest(UBYTE flag, GRID_WINDOW_REQ *grid_req, TAG *request_handle, GRID_WINDOW_RESP *grid_resp)
{
    return (GetInstance<Core_4_0CommonMock>().APISchGridWindowEventsRequest(flag, grid_req, request_handle, grid_resp));
}

STATUS APISchCancelGridWindowEventsRequest(UBYTE flag, TAG *request_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APISchCancelGridWindowEventsRequest(flag, request_handle));
}

/* Mock Function Implementation - Event Property */
STATUS APIRequestEventProperty(const EVENT_PROPERTY_REQUEST *request, EVENT_PROPERTY_RESPONSE *response, ULONG *request_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APIRequestEventProperty(request, response, request_handle));
}

STATUS APICancelEventPropertyRequest(ULONG request_handle)
{
    return (GetInstance<Core_4_0CommonMock>().APICancelEventPropertyRequest(request_handle));
}

STATUS APIGetEventPropertySync(DVB_EVENT_REF event, EVENT_PROPERTY *event_property, UBYTE *num_properties)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetEventPropertySync(event, event_property, num_properties));
}

/* Mock Function Implementation - Series CRID and Event Info */
STATUS APISchGetSeriesCridInfo(DVB_EVENT_REF event_ref, CRID_INFO *crid_info)
{
    return (GetInstance<Core_4_0CommonMock>().APISchGetSeriesCridInfo(event_ref, crid_info));
}

STATUS APISchGetEventInfoByEventId(const DVB_EVENT_REF *dvb_event_ref, GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size)
{
    return (GetInstance<Core_4_0CommonMock>().APISchGetEventInfoByEventId(dvb_event_ref, event_info, max_size));
}

STATUS APISchGetEventInfoByTime(const SERVICE_REF *service_ref, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event)
{
    return (GetInstance<Core_4_0CommonMock>().APISchGetEventInfoByTime(service_ref, present_following, max_size, grid_event));
}

/* Mock Function Implementation - Extended Event Info */
STATUS APIGetExtendedEventInfo(SERVICE_REF *service_reference, USHORT event_id, EXTENDED_EVENT_INFO *event_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetExtendedEventInfo(service_reference, event_id, event_info));
}

STATUS APIRetrieveExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, USHORT *max_size, BOOLEAN time_search)
{
    return (GetInstance<Core_4_0CommonMock>().APIRetrieveExtendedEventInfo(dvb_event_ref, date_time, event_description, max_size, time_search));
}

STATUS APIGetEventRepeatInfo(const DVB_EVENT_REF *event_reference, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetEventRepeatInfo(event_reference, num_repeat_info, event_repeat_info));
}


/* Mock Function Implementation for File Manager */
STATUS FMInit(const FAT *flash_files)
{
    return (GetInstance<Core_4_0CommonMock>().FMInit(flash_files));
}

/* Mock Function Implementation - DNS Hostname Resolution */
int gethostbynameex(char *name, int dns_query_flag, ASYNC_DNS_QUERY * async_dns_query, PFHOSTENT *p_host)
{
    return (GetInstance<Core_4_0CommonMock>().gethostbynameex(name, dns_query_flag, async_dns_query, p_host));
}

/* Mock Function Implementation - Time Conversion */
TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
    return (GetInstance<Core_4_0CommonMock>().ConvertNdsTimeToTimeStamp(p_ndsTime));
}

/* Mock Function Implementation - Key Press Tracking */
STATUS APIGetTicksSinceLastKeyPress(ULONG *num_ticks)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetTicksSinceLastKeyPress(num_ticks));
}

/* Mock Function Implementation - Schedule EPG Information */
STATUS APIGetSchEpgInformation(SERVICE_REF service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetSchEpgInformation(service_reference, event_id, epg_info, epg_info_length));
}

/* Mock Function Implementation - Record/Replay Access Info */
STATUS APIPfGetRecordReplayAccessInfo(DESC_INPUT_DATA desc_input, UBYTE *access_info, UBYTE num_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().APIPfGetRecordReplayAccessInfo(desc_input, access_info, num_bytes));
}

STATUS APIGetRecordReplayAccessInfoEx(TABLE_TYPE table_type, DESC_INPUT_DATA desc_input, UBYTE *access_info, UBYTE num_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetRecordReplayAccessInfoEx(table_type, desc_input, access_info, num_bytes));
}

/* Mock Function Implementation - SDT and EIT Initialization */
STATUS InitSdtMode(TABLE_TYPE mode)
{
    return (GetInstance<Core_4_0CommonMock>().InitSdtMode(mode));
}

STATUS InitEitServices(ULONG num_services, UBYTE *num_days)
{
    return (GetInstance<Core_4_0CommonMock>().InitEitServices(num_services, num_days));
}

/* Mock Function Implementation - Restart Catchup Capabilities */
STATUS APIGetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj)
{
    return (GetInstance<Core_4_0CommonMock>().APIGetRestartCatchupCapabilities(req_type, req_obj, resp_obj));
}

/* Mock Function Implementation - NCI NVRAM Erase */
void NCIEraseNdsNvram(UBYTE value)
{
    GetInstance<Core_4_0CommonMock>().NCIEraseNdsNvram(value);
}

STATUS APIOfsGetObjectNameList(UBYTE *ofs_url, USHORT *no_of_objects,
                               OBJECT_REQUEST *object_request,
                               OBJ_NAME_LIST *obj_name_list)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsGetObjectNameList(ofs_url, no_of_objects, object_request, obj_name_list));
}

STATUS APIOfsGetNoOfObjects(UBYTE *ofs_url, UBYTE *obj_path,
                            USHORT *no_of_objects)
{
    return (GetInstance<Core_4_0CommonMock>().APIOfsGetNoOfObjects(ofs_url, obj_path, no_of_objects));
}

STATUS CLIENT_GetTPListAppInfo(void *app_info)
{
    return (GetInstance<Core_4_0CommonMock>().CLIENT_GetTPListAppInfo(app_info));
}

/* CORE_ bridge functions for casm (ca_core.h) */
int CORE_PostApplicationEvent(ULONG event, void *payload, int payload_length)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_PostApplicationEvent(event, payload, payload_length));
}

BOOLEAN CORE_IsFullScreenOSD(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_IsFullScreenOSD());
}

BOOLEAN CORE_IsInteractiveAppRunning(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_IsInteractiveAppRunning());
}

HANDLE CORE_MAlloc(ULONG num_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_MAlloc(num_bytes));
}

HANDLE CORE_MLock(const HANDLE handle)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_MLock(handle));
}

void CORE_MUnlock(const HANDLE handle)
{
    GetInstance<Core_4_0CommonMock>().CORE_MUnlock(handle);
}

void CORE_MFree(const HANDLE handle)
{
    GetInstance<Core_4_0CommonMock>().CORE_MFree(handle);
}

HANDLE CORE_SetAlarm(ULONG delay, void (*AlarmCallback)(HANDLE))
{
    return (GetInstance<Core_4_0CommonMock>().CORE_SetAlarm(delay, AlarmCallback));
}

void CORE_CancelAlarm(HANDLE handle)
{
    GetInstance<Core_4_0CommonMock>().CORE_CancelAlarm(handle);
}

TAG CORE_DisplayBitmap(USHORT x, USHORT y, const UBYTE *bitmap)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_DisplayBitmap(x, y, bitmap));
}

void CORE_ClearBitmap(TAG tag)
{
    GetInstance<Core_4_0CommonMock>().CORE_ClearBitmap(tag);
}

UBYTE CORE_GetFrameTime(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetFrameTime());
}

void CORE_GuiAddSimpleGraphicObjectToListFromParms(TAG *object, USHORT *parms,
                                                    BOOLEAN fp_scroll,
                                                    FP_ANIM_PROPS *fp_scroll_props)
{
    GetInstance<Core_4_0CommonMock>().CORE_GuiAddSimpleGraphicObjectToListFromParms(
        object, parms, fp_scroll, fp_scroll_props);
}

USHORT CORE_GuiDisplayGraphicObject(TAG go_tag)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GuiDisplayGraphicObject(go_tag));
}

USHORT CORE_GuiRemoveGraphicObject(TAG go_tag)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GuiRemoveGraphicObject(go_tag));
}

void *CORE_GuiGetGraphicObjectMemory(TAG go_tag)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GuiGetGraphicObjectMemory(go_tag));
}

/* Additional CORE_ bridge functions from ca_core.h (migrated from casm stubs) */
void CORE_CaStartDecoding(TAG connection, USHORT elementary_pid)
{
    GetInstance<Core_4_0CommonMock>().CORE_CaStartDecoding(connection, elementary_pid);
}

void CORE_CaStopDecoding(TAG connection, USHORT elementary_pid)
{
    GetInstance<Core_4_0CommonMock>().CORE_CaStopDecoding(connection, elementary_pid);
}

UBYTE *CORE_LockSISubTable(HANDLE subtable_tag)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_LockSISubTable(subtable_tag));
}

void CORE_UnlockSISubTable(HANDLE subtable_tag)
{
    GetInstance<Core_4_0CommonMock>().CORE_UnlockSISubTable(subtable_tag);
}

UBYTE *CORE_NextSISubTableSection(HANDLE subtable_tag)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_NextSISubTableSection(subtable_tag));
}

void CORE_DisableSISubTable(HANDLE handle)
{
    GetInstance<Core_4_0CommonMock>().CORE_DisableSISubTable(handle);
}

HANDLE CORE_EnableSISubTable(TAG connection, USHORT PID, const SUB_TABLE_ID *sub_table_id,
                              void (*FnSTAvailable)(HANDLE context))
{
    return (GetInstance<Core_4_0CommonMock>().CORE_EnableSISubTable(connection, PID,
                                                                     sub_table_id, FnSTAvailable));
}

USHORT CORE_GetNdsPdtPid(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetNdsPdtPid());
}

int CORE_DownloadSoftware(const DOWNLOAD *download)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_DownloadSoftware(download));
}

int CORE_SwitchSoftware(ULONG software_version)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_SwitchSoftware(software_version));
}

int CORE_GetCurrentTime(struct tm *ansi_time)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetCurrentTime(ansi_time));
}

int CORE_GetLocalTime(struct tm *ansi_time)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetLocalTime(ansi_time));
}

int CORE_GetCurrentTimeSince1970(ULONG *p_current_time)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetCurrentTimeSince1970(p_current_time));
}

UBYTE *CORE_GetWpFlashAddr(TABLE_CODE flash_code)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetWpFlashAddr(flash_code));
}

void CORE_SetCciData(ULONG x_connection, UBYTE cci_byte)
{
    GetInstance<Core_4_0CommonMock>().CORE_SetCciData(x_connection, cci_byte);
}

void CORE_InitialiseAntiTaping(void)
{
    GetInstance<Core_4_0CommonMock>().CORE_InitialiseAntiTaping();
}

void CORE_ConfigureMacrovisionV6(UBYTE length, UBYTE *data)
{
    GetInstance<Core_4_0CommonMock>().CORE_ConfigureMacrovisionV6(length, data);
}

void CORE_ConfigureMacrovisionV7(UBYTE length, UBYTE *data)
{
    GetInstance<Core_4_0CommonMock>().CORE_ConfigureMacrovisionV7(length, data);
}

HDI_STATUS CORE_SetMacrovisionAntiTaping(TAG xconnection, BOOLEAN taping_prevented)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_SetMacrovisionAntiTaping(xconnection,
                                                                             taping_prevented));
}

void CORE_SetMaxEcmComponentsToSvm(int max_components)
{
    GetInstance<Core_4_0CommonMock>().CORE_SetMaxEcmComponentsToSvm(max_components);
}

USHORT CORE_GetReportBackDiagStatus(USHORT prev_status, RETURNPATH_OP_TYPE rp_op_type,
                                     CBS_STATUS rp_op_status)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetReportBackDiagStatus(prev_status,
                                                                            rp_op_type,
                                                                            rp_op_status));
}

ETH_STATUS CORE_GetEthernetInterfaceStatus(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetEthernetInterfaceStatus());
}

USHORT CORE_EthernetDisconnect(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_EthernetDisconnect());
}

USHORT CORE_EthernetConnect(BYTE *username, BYTE *password, UBYTE *phone_no,
                             USHORT *modem_link_status)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_EthernetConnect(username, password,
                                                                    phone_no, modem_link_status));
}

void CORE_HandleDataToIrd(UBYTE *buffer, LONG length)
{
    GetInstance<Core_4_0CommonMock>().CORE_HandleDataToIrd(buffer, length);
}

ULONG CORE_GetDefaultDecXconn(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetDefaultDecXconn());
}

ULONG CORE_GetGlobalSIConnection(void)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_GetGlobalSIConnection());
}

void CORE_PurchaseDataBundle(USHORT event_id, USHORT service_id,
                              USHORT transport_stream_id, USHORT original_network_id,
                              UBYTE *purchase_bundle, TAG xconnection)
{
    GetInstance<Core_4_0CommonMock>().CORE_PurchaseDataBundle(event_id, service_id,
                                                               transport_stream_id,
                                                               original_network_id,
                                                               purchase_bundle, xconnection);
}

int CORE_PostApplicationEventEx(ULONG event, void *payload, int payload_length,
                                 UBYTE queue_priority)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_PostApplicationEventEx(event, payload,
                                                                           payload_length,
                                                                           queue_priority));
}

void CORE_GetIrdCaNumber(ULONG *ca_number)
{
    GetInstance<Core_4_0CommonMock>().CORE_GetIrdCaNumber(ca_number);
}

int CORE_ReadNvram(int nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_ReadNvram(nvram_area_type, addr,
                                                              data_length, data_addr));
}

int CORE_WriteNvram(int nvram_area_type, ULONG addr, ULONG data_length, void *data_addr)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_WriteNvram(nvram_area_type, addr,
                                                               data_length, data_addr));
}

int CORE_RequestNvram(int nvram_area_type, ULONG number_bytes)
{
    return (GetInstance<Core_4_0CommonMock>().CORE_RequestNvram(nvram_area_type, number_bytes));
}

}
