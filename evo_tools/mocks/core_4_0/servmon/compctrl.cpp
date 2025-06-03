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
 * compctrl.cpp
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 05-12-2024
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for compctrl.c file. it uses Unique class object to handle C to CPP call transition.
 */

#include "compctrlMock.h"

SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];
OS_EVENT *SVM_EV_QUEUE;
OS_EVENT *APP_EV_QUEUE;
extern "C"
{
STATUS XCGetCoreConnection (XCONNECTION xconnection, CORE_CONNECTION **pccon)
{
    return GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetCoreConnection(xconnection, pccon);
}
XC_DECODER_CONSUMER dec_cons;
XC_DECODER_CONSUMER *XCGetDecoderConsumer(CORE_CONNECTION *pcc)
{
    return GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetDecoderConsumer(*pcc);
}

BOOLEAN GetCurrentServiceId(CORE_CONNECTION *pcc, USHORT *service_id)
{
    return GetInstance<Core_4_0_Servmon_CompctrlMock>().GetCurrentServiceId(pcc, service_id);
}

void MockUpdatePid(MODULE *self, USHORT service_id)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().UpdatePid(self,service_id);
}
void InitSVMVideoModule(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().InitSVMVideoModule();
}
void InitSVMAudioModule(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().InitSVMAudioModule();
}
void InitSVMLowSpdModule(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().InitSVMLowSpdModule();
}
void InitSVMSubtitleModule(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().InitSVMSubtitleModule();
}
void InitSVMTeletextModule(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().InitSVMTeletextModule();
}
void InitSVMDsmccModule(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().InitSVMDsmccModule();
}
void InitSVMNDSPrivateTriggerModule(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().InitSVMNDSPrivateTriggerModule();
}
MODULE * GetSVMVideoModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSVMVideoModule(module_indx));
}
MODULE * GetSVMAudioModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSVMAudioModule(module_indx));
}
MODULE* GetSVMLowSpdModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSVMLowSpdModule(module_indx));
}
MODULE * GetSVMSubtitleModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSVMSubtitleModule(module_indx));
}
MODULE * GetSVMTeletextModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSVMTeletextModule(module_indx));
}
MODULE *GetSVMDsmccModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSVMDsmccModule(module_indx));
}
MODULE * GetSVMNDSPrivateTriggerModule (UBYTE module_indx)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSVMNDSPrivateTriggerModule(module_indx));
}
void ConvertDeviceTypeToSpecficConsType(CORE_DEVICE_CLASS *dev_class, CONSUMER_DEV_TYPE *cons_dev_type)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().ConvertDeviceTypeToSpecficConsType(dev_class, cons_dev_type);
}
USHORT XCGetServiceId(CORE_CONNECTION *pcc)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetServiceId(pcc));
}
STATUS ExtractStreamTypeFromPid(USHORT service_id, UBYTE *stream_type, UBYTE *aac_type_byte, UBYTE *ac3_desc_type, USHORT es_pid, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().ExtractStreamTypeFromPid(service_id, stream_type, aac_type_byte, ac3_desc_type, es_pid, xconnection));
}
BOOLEAN XCIsNWFilePlaybackXConnection (XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCIsNWFilePlaybackXConnection (xconnection));
}
BOOLEAN IsNWFilePbkPMTUpdated(XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().IsNWFilePbkPMTUpdated(xconnection));
}
BOOLEAN IsNWFilePlaybackCodecChangeDetected(XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().IsNWFilePlaybackCodecChangeDetected(xconnection));
}
STATUS XCGetLock(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetLock());
}
STATUS XCFreeLock()
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCFreeLock());
}
BOOLEAN GetDigitalAudioInterfaceCapab(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetDigitalAudioInterfaceCapab());
}
void GetAudioPortInfo(DIGITAL_AUDIO_OUTPUT_TYPE output_type,DIGITAL_AUDIO_PORT_INFO *audio_port_info)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().GetAudioPortInfo(output_type, audio_port_info);
}
HDI_STATUS HDISetDigitalAudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDISetDigitalAudioSourceXt(decoder, output, source));
}
void SetAudioPortInfo(DIGITAL_AUDIO_PORT_INFO port_info)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().SetAudioPortInfo(port_info);
}
IEC958_SUPPORT GetIEC958Support(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetIEC958Support());
}
void GetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES *audio_result)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().GetIEC958AudioSourceResult(audio_result);
}
HDI_STATUS HDISetIEC958AudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDISetIEC958AudioSourceXt(decoder,source));
}
BOOLEAN IsClearPidSupported(DEVICE_NO device_no)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().IsClearPidSupported(device_no));
}
XCONNID GetXconnIdForAbrVod(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetXconnIdForAbrVod());
}
HDI_STATUS HDIDisablePcrRecoveryXt(DEVICE_NO demux_device)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDIDisablePcrRecoveryXt(demux_device));
}
STATUS SetConsumerPids (DEVICE_NO device_no, XCONNECTION xconnection, UBYTE num_components, ESDESC *es_desc)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().SetConsumerPids (device_no, xconnection, num_components, es_desc));
}
STATUS TimerClearTimerEx (UBYTE source_id, ULONG timer_id)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().TimerClearTimerEx(source_id, timer_id));
}
void ParsePMTForAudioComponents( UBYTE *section_data, AUDIO_COMPONENT_IN_PMT *audio_info_in_pmt, UBYTE* total_num_audio_in_pmt, UBYTE max_num_audios )
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().ParsePMTForAudioComponents(section_data, audio_info_in_pmt, total_num_audio_in_pmt, max_num_audios );
}
AUDIO_PREFERENCE GetAudioTypePreference(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetAudioTypePreference());
}
DOLBYDIGITAL_STATUS GetDolbyDigitalEnableStatus(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetDolbyDigitalEnableStatus());
}
STATUS XCGetPmtContext(XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetPmtContext(xconnection,pmt_context));
}
void CheckAndStopAudioFilePlay(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().CheckAndStopAudioFilePlay();
}
SERVICE_CONTROL_STATUS ServiceControlState(CORE_CONNECTION *pcc)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().ServiceControlState(pcc));
}
UBYTE OSGetTaskID (void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().OSGetTaskID());
}
STATUS TimerSetTimerEx(ULONG *timer_id, ULONG delay, OS_EVENT *pevent,
                      UBYTE dest_id, UBYTE source_id, ULONG msg_ev )
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().TimerSetTimerEx(timer_id, delay, pevent, dest_id, source_id, msg_ev));
}
int CA_DisableService(TAG connection)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().CA_DisableService(connection));
}
STATUS CONTEXT_GetContextByXconnection(XCONNECTION xconn, CONTEXT **pcontext)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().CONTEXT_GetContextByXconnection(xconn, pcontext));
}
BOOLEAN IsModuleEnabled(MODULE *module, CONTEXT *context)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().IsModuleEnabled(module, context));
}
XCONNID GetXconnIdForStreamFromVerticalDevice(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetXconnIdForStreamFromVerticalDevice());
}
STATUS ExtractPcrPid(USHORT service_id, USHORT *pcr_pid, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().ExtractPcrPid(service_id, pcr_pid, xconnection));
}
HDI_STATUS HDIEnablePcrRecoveryXt(DEVICE_NO demux_device)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDIEnablePcrRecoveryXt(demux_device));
}
void UpdateNWFilePlaybackCodecChangeFlag(XCONNECTION xconnection, BOOLEAN flag)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().UpdateNWFilePlaybackCodecChangeFlag(xconnection, flag);
}
void GetCurrentServiceRef(CORE_CONNECTION *pcc, SERVICE_REF *service_ref)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().GetCurrentServiceRef(pcc, service_ref);
}
void ConvertXLocatorToDVB(const XLOCATOR_EVENT *event_ref, DVB_EVENT_REF *dvb_event_ref)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().ConvertXLocatorToDVB(event_ref, dvb_event_ref);
}
OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().OSQEasyPostDlyLoop(payload, payload_size, pevent, source_id, dest_id, msg_ev, delay, attempts));
}
STATUS AMSMGR_GenerateStreamStatus (USHORT es_pid, PL_COMPONENT_STATUS *payload)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().AMSMGR_GenerateStreamStatus (es_pid, payload));
}
STATUS SearchPmtForCurrentAudioInfo( XCONNECTION xconnection, USHORT current_es_pid,
                                     ISO639 current_lang, CURRENT_AUDIO_INFO *audio_info, USHORT service_id )
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().SearchPmtForCurrentAudioInfo( xconnection, current_es_pid, current_lang, audio_info, service_id ));
}
STATUS GetAudioPref(LANG_PREF preference, ISO639 *lang)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetAudioPref(preference, lang));
}
STATUS GetSubtitlesPref(LANG_PREF preference,ISO639 *lang)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetSubtitlesPref(preference, lang));
}
STATUS ExtractComponentType(USHORT service_id, UBYTE component_tag,
                            COMPONENT_TYPE *component_type, XCONNECTION xconnection)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().ExtractComponentType(service_id, component_tag, component_type, xconnection));
}
STATUS ExtractSelectedComponentInfo( USHORT service_id, XCONNECTION xconnection,
                                     SELECTED_COMPONENT_INFO *comp_info)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().ExtractSelectedComponentInfo(service_id, xconnection, comp_info));
}
STATUS ActionEnableCaService(void *payload)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().ActionEnableCaService(payload));
}
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().OSQEasyPost(payload, payload_size, pevent, source_id, dest_id, msg_ev));
}
STATUS RESGetConsumerClass(CORE_DEVICE_TYPE cons_type, CONSUMER_CLASS **cons_class)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().RESGetConsumerClass(cons_type, cons_class));
}
HDI_STATUS HDISetAudioRouting(AUDIO_ROUTING routing_mode)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDISetAudioRouting(routing_mode));
}
BOOLEAN isAlternateLanguageMatched(ULONG preflang, ULONG isolang)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().isAlternateLanguageMatched(preflang,isolang));
}
BOOLEAN GetDolbyDigitalDecoderSupport(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetDolbyDigitalDecoderSupport());
}
DOLBYDIGITAL_OPMODE GetDolbyDigitalOperationalMode (void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().GetDolbyDigitalOperationalMode());
}
HDI_STATUS HDISetDolbyDigitalOpMode(DOLBY_OP_MODE mode)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDISetDolbyDigitalOpMode(mode));
}
void GetIEC958OutputPref(IEC958_OUTPUT_PREF* iec958Pref)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().GetIEC958OutputPref(iec958Pref);
}
void SetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES audio_result)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().SetIEC958AudioSourceResult(audio_result);
}
STATUS XCGetXconnType(XCONNECTION xconnection, XCONNTYPE * xconn_type)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetXconnType(xconnection, xconn_type));
}
STATUS XCGetDefaultContextPcc(CORE_CONNECTION **pccon)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetDefaultContextPcc(pccon));
}
HDI_STATUS HDISHIM_SetDigitalAudioOutputPreference(DEVICE_NO decoder,DIGITAL_AUDIO_OUTPUT output_device ,DIGITAL_AUDIO_USER_PREFERNCE output_preference)
{
    return GetInstance<Core_4_0_Servmon_CompctrlMock>().HDISHIM_SetDigitalAudioOutputPreference(decoder,output_device,output_preference);
}
BOOLEAN IsAllMediaDevicesClosed(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().IsAllMediaDevicesClosed());
}
XCONNECTION XCGetAudioDecoderXconnection(void)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().XCGetAudioDecoderXconnection());
}
HDI_STATUS HDIStopAudioXt(DEVICE_NO decoder)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDIStopAudioXt(decoder));
}
HDI_STATUS HDIStartAudioXt(DEVICE_NO decoder)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDIStartAudioXt(decoder));
}
HDI_STATUS HDIReleaseAudioResources(XCONNECTION xconn, BOOLEAN ms_audio_stop_needed, BOOLEAN *is_ms_audio_stop_done)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDIReleaseAudioResources(xconn, ms_audio_stop_needed, is_ms_audio_stop_done));
}
HDI_STATUS HDIReaquireAudioResources(XCONNECTION xconn, BOOLEAN ms_audio_start_needed)
{
    return(GetInstance<Core_4_0_Servmon_CompctrlMock>().HDIReaquireAudioResources(xconn, ms_audio_start_needed));
}
void MockDisablePid(MODULE *self)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().DisablePid(self);
}
STATUS CONTEXT_HandlePendingSwap(void)
{
    GetInstance<Core_4_0_Servmon_CompctrlMock>().CONTEXT_HandlePendingSwap();
}
}
