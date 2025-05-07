/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE 1.5
*  Task/Module Name    : SERVICE MONITOR
*  File Name           : svmaudio.h
*  Author              : John Wood
*  Originated          : 19/11/96 16:49:58
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   muralis  $$Date:   Nov 30 2004 17:20:14  $
*
******************************************************************************/

#ifndef SVMAUDIO_HEADER
#define SVMAUDIO_HEADER

typedef struct _audio_digital_source_result_
{
    BOOLEAN                 result_setting;
    DIGITAL_AUDIO_SOURCES   audio_result;
}AUDIO_DIGITAL_SOURCE_RESULT;

typedef struct
{
    BOOLEAN                         enabled;
    DIGITAL_AUDIO_OUTPUT_TYPE       output_type;
    DIGITAL_AUDIO_OUTPUT_FORMAT     output_format;
    DIGITAL_AUDIO_FORMAT_PREFERNCE  user_pref_format;
    DIGITAL_AUDIO_FORMAT_PREFERNCE  current_set_format;
    DIGITAL_AUDIO_DELAY_INFO        audio_delay_info;
    BOOLEAN                         output_inuse;
	AUDIO_DIGITAL_SOURCE_RESULT     source_result;
}DIGITAL_AUDIO_PORT_INFO;

void GetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES *audio_result);
void SetIEC958AudioSourceResult(DIGITAL_AUDIO_SOURCES audio_result);
void SetDolbyDigitalDecoderSupport(BOOLEAN supported);
BOOLEAN GetDolbyDigitalDecoderSupport(void);

void SetDDOperationalModeSwitchingSupport(OPMODE_SUPPORT supported);
OPMODE_SUPPORT GetDDOperationalModeSwitchingSupport(void);

DOLBYDIGITAL_STATUS GetDolbyDigitalEnableStatus(void);
void SetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status);

DOLBYDIGITAL_OPMODE GetDolbyDigitalOperationalMode(void);
void SetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE dd_opmode);

void SetIEC958Support(IEC958_SUPPORT iec958Support);
IEC958_SUPPORT GetIEC958Support(void);


void SetAudioPortInfo(DIGITAL_AUDIO_PORT_INFO port_info);
void GetAudioPortInfo(DIGITAL_AUDIO_OUTPUT_TYPE output_type,DIGITAL_AUDIO_PORT_INFO *audio_port_info);


void SetIEC958OutputPref(IEC958_OUTPUT_PREF iec958Pref);
void GetIEC958OutputPref(IEC958_OUTPUT_PREF* iec958Pref);

BOOLEAN GetDigitalAudioInterfaceCapab(void);
void SetDigitalAudioInterfaceCapab(BOOLEAN audointerface);
void DetermineAudioDecoderSupport(void);

STATUS ActionAudioLang(void *payload);
STATUS ActionOverrideAudioLang(void *payload);
STATUS ActionSetAudioEncodingFormat(void *payload);
void AudioRunning(BOOLEAN video_running, MODULE *audio_module);
STATUS GetAudioOverrideLanguage(ISO639 *language);
BYTE GetComputedAudioVolumeAdjust( BYTE audio_level, BYTE min_level, BYTE max_level);
/* CQ 877839 */
#ifdef VOLUME_COMPENSATION_SDT
void SetVolumeCompensation(const SERVICE_REF service_reference);
#endif

void InitSVMAudioModule(void);
MODULE *GetSVMAudioModule (UBYTE module_indx);	/* This interface shall only be called during svmtask init*/

#ifdef ENABLE_AUTO_EDID_SUPPORT
void GetEdidAudioPref(_out_ DOLBYDIGITAL_STATUS *dd_status, _out_ USHORT *user_pref_format);
void ResetAudioPreferenceOnHdmiUnplug(void);
void SelectAutoEdidAudioPreference(void);
#endif
/*******************************************************************************
 *
 *  Function Name : GetPreferedAudioPid
 *  Description   : extracts  pid of the Audio stream if any
 *
 *  Parameters    : In: ptr to section, out ptr to audio_pid & component_tag,
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void GetPreferedAudioPid(XCONNECTION xconnection, UBYTE *section, USHORT *audio_pid);

#endif


