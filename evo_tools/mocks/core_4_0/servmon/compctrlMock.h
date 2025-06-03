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
 * @brief This file contains the Mock Class header file GTest L1 Test cases
    for compctrl.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef COMPCTRL_MOCK_HEADER
#define COMPCTRL_MOCK_HEADER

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
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiaudio.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_pvr.h"
#include "shimip.h"
#include "hdishim_common.h"
#include "hdishim_av.h"
#endif


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "comp_info.h"
#include "sienq.h"
#include "xconn.h"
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
#include "dfiltbuf.h"
#include "low_spd.h"
#include "pes.h"
#include "nwplbsi.h"
/* GET - IP  CQ1134276 */
#include "coresock.h"
#include "netutils.h"


#include "private_data.h"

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

using namespace ::testing;

class Core_4_0_Servmon_CompctrlMock :public EvoModuleMock
{
public:
    virtual ~Core_4_0_Servmon_CompctrlMock(){}

    /* mock api */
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
    MOCK_METHOD(HDI_STATUS, HDISetDigitalAudioSourceXt, (DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source), ());
    MOCK_METHOD(void, SetAudioPortInfo, (DIGITAL_AUDIO_PORT_INFO port_info), ());
    MOCK_METHOD(    IEC958_SUPPORT, GetIEC958Support, (), ());
    MOCK_METHOD(void, GetIEC958AudioSourceResult, (DIGITAL_AUDIO_SOURCES *audio_result), ());
    MOCK_METHOD(HDI_STATUS, HDISetIEC958AudioSourceXt, (DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source), ());
    MOCK_METHOD(BOOLEAN, IsClearPidSupported, (DEVICE_NO device_no), ());
    MOCK_METHOD(XCONNID, GetXconnIdForAbrVod, (), ());
    MOCK_METHOD(HDI_STATUS, HDIDisablePcrRecoveryXt, (DEVICE_NO demux_device), ());
    MOCK_METHOD(STATUS, SetConsumerPids, (DEVICE_NO device_no, XCONNECTION xconnection, UBYTE num_components, ESDESC *es_desc), ());
    MOCK_METHOD(STATUS, TimerClearTimerEx, (UBYTE source_id, ULONG timer_id), ());
    MOCK_METHOD(void, ParsePMTForAudioComponents, ( UBYTE *section_data, AUDIO_COMPONENT_IN_PMT *audio_info_in_pmt, UBYTE* total_num_audio_in_pmt, UBYTE max_num_audios ), ());
    MOCK_METHOD(AUDIO_PREFERENCE, GetAudioTypePreference, (), ());
    MOCK_METHOD(DOLBYDIGITAL_STATUS, GetDolbyDigitalEnableStatus, (), ());
    MOCK_METHOD(STATUS, XCGetPmtContext, (XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context), ());
    MOCK_METHOD(void, CheckAndStopAudioFilePlay, (), ());
    MOCK_METHOD(SERVICE_CONTROL_STATUS, ServiceControlState, (CORE_CONNECTION *pcc), ());
    MOCK_METHOD(UBYTE, OSGetTaskID, (), ());
    MOCK_METHOD(STATUS, TimerSetTimerEx, (ULONG *timer_id, ULONG delay, OS_EVENT *pevent,
                          UBYTE dest_id, UBYTE source_id, ULONG msg_ev ), ());
    MOCK_METHOD(int, CA_DisableService, (TAG connection), ());
    MOCK_METHOD(STATUS, CONTEXT_GetContextByXconnection, (XCONNECTION xconn, CONTEXT **pcontext), ());
    MOCK_METHOD(BOOLEAN, IsModuleEnabled, (MODULE *module, CONTEXT *context), ());
    MOCK_METHOD(XCONNID, GetXconnIdForStreamFromVerticalDevice, (), ());
    MOCK_METHOD(STATUS, ExtractPcrPid, (USHORT service_id, USHORT *pcr_pid, XCONNECTION xconnection), ());
    MOCK_METHOD(HDI_STATUS, HDIEnablePcrRecoveryXt, (DEVICE_NO demux_device), ());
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
    MOCK_METHOD(HDI_STATUS, HDISetAudioRouting, (AUDIO_ROUTING routing_mode), ());
    MOCK_METHOD(BOOLEAN, isAlternateLanguageMatched, (ULONG preflang, ULONG isolang), ());
    MOCK_METHOD(BOOLEAN, GetDolbyDigitalDecoderSupport, (), ());
    MOCK_METHOD(DOLBYDIGITAL_OPMODE, GetDolbyDigitalOperationalMode, (), ());
    MOCK_METHOD(HDI_STATUS, HDISetDolbyDigitalOpMode, (DOLBY_OP_MODE mode), ());
    MOCK_METHOD(void, GetIEC958OutputPref, (IEC958_OUTPUT_PREF* iec958Pref), ());
    MOCK_METHOD(void, SetIEC958AudioSourceResult, (DIGITAL_AUDIO_SOURCES audio_result), ());
    MOCK_METHOD(STATUS, XCGetXconnType, (XCONNECTION xconnection, XCONNTYPE * xconn_type), ());
    MOCK_METHOD(STATUS, XCGetDefaultContextPcc, (CORE_CONNECTION **pccon), ());
    MOCK_METHOD(HDI_STATUS,HDISHIM_SetDigitalAudioOutputPreference,(DEVICE_NO decoder,DIGITAL_AUDIO_OUTPUT output_device ,DIGITAL_AUDIO_USER_PREFERNCE output_preference),());
    MOCK_METHOD(BOOLEAN, IsAllMediaDevicesClosed, (), ());
    MOCK_METHOD(BOOLEAN, IsAudioResourcesReleased, (), ());
    MOCK_METHOD(XCONNECTION, XCGetAudioDecoderXconnection, (), ());
    MOCK_METHOD(HDI_STATUS, HDIStopAudioXt, (DEVICE_NO decoder), ());
    MOCK_METHOD(HDI_STATUS, HDIStartAudioXt, (DEVICE_NO decoder), ());
    MOCK_METHOD(HDI_STATUS, HDIReleaseAudioResources, (XCONNECTION xconn, BOOLEAN ms_audio_stop_needed, BOOLEAN *is_ms_audio_stop_done), ());
    MOCK_METHOD(HDI_STATUS, HDIReaquireAudioResources, (XCONNECTION xconn, BOOLEAN ms_audio_start_needed), ());
    MOCK_METHOD(void, DisablePid, (MODULE *self), ());
    MOCK_METHOD(STATUS, CONTEXT_HandlePendingSwap, (), ());
};

#endif /* COMPCTRL_MOCK_HEADER */

