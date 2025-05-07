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
*  File Name           : compctrl.h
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
*  $Revision:   1.13  $$Author:   muralis  $$Date:   Sep 08 2004 15:12:46  $
*
******************************************************************************/

#ifndef COMPCTRL_HEADER
#define COMPCTRL_HEADER

#define MAX_VALID_PCR   (0x1FFE)


/* Modules - video, audio, low speed, subtitles, teletext, dsmcc, nds private trigger and closed captions */

typedef union _COMPONENT_OVERRIDE_TYPE_
{
    AUDIO_COMPONENT_TYPE     audio_type;
    SUBTITLE_COMPONENT_TYPE  subtitle_type;
} COMPONENT_OVERRIDE_TYPE;

/* Function Prototypes */
void DisableModule(MODULE *self);
void StartModule(MODULE *self);
void StopModule (MODULE *self);
void UpdatePid(MODULE *self, USHORT service_id);
void GetAudioLanguagePid(MODULE *self, USHORT service_id, USHORT *es_pid);
void ProcessDecodeStatus(MODULE *self, BOOLEAN component_running);
void UpdateCurrentLanguageData(MODULE *self, LANG_PREF new_pref, ISO639 new_lang, SUBTITLE_INFO subtitle_info);
STATUS EnquirePreferenceLanguage(MODULE *self, LANG_PREF preference, ISO639 *language);
STATUS EnquireCurrentLanguage(MODULE *self, LANG_PREF *preference, ISO639 *lang);
STATUS EnquireCurrentAudioType(XCONNECTION xconn, MODULE *self, AUDIO_COMPONENT_TYPE *audio_type, USHORT service_id);
STATUS RequestNewLanguage(MODULE *self, ISO639 language, LANG_PREF preference, UBYTE lang_index);
COMPONENT_STATUS ComponentState(MODULE *module);
void UpdateComponentStatus(MODULE *self, COMPONENT_STATUS status);
void DisableAllComponents(XC_DECODER_CONSUMER *dec_cons);
void UpdateAllComponentPids(USHORT service_id, XC_DECODER_CONSUMER *pcons);
STATUS ActionEnableComponent(void *payload);
STATUS ActionSelectComponent(void *payload);
STATUS ActionControlTimeout(void *payload);
STATUS ActionCaStopDecoding(void *payload);
STATUS ActionCaStartDecoding(void *payload);
STATUS ActionCADRMViewingproblem(void *payload);
STATUS ActionCADRMFingerPrint(void *payload);
#ifdef ENABLE_USBCAM_SUPPORT
STATUS ActionNotifyUnknownCAS(void *payload);
#endif/*ENABLE_USBCAM_SUPPORT*/
void GetCompModules(XC_DECODER_CONSUMER *pdc);

#if defined (ENABLE_SVM_LDAI_SUPPORT) || defined (FEATURE_DAI_SDK)
void RestoreAudioLanguageChange(void);
void ClearStoredAudioLanguageChangeInfo(void);
#endif
void ComponentRunning(MODULE *self);
void ComponentNotRunning(MODULE *self);
void DisableCaSystem(XCONNECTION xconnection);
STATUS SetUserPreferredAudioRouting (AUDIO_ROUTING ar);
STATUS RequestNewSubtitleType(MODULE *self, SUBTITLE_TYPE_PREF sub_type_pref);

STATUS StoreAdvanceOverrideLanguage( ISO639* language,
                                             COMPONENT_OVERRIDE_SELECTION_INFO * info,
                                             SUBTITLE_INFO * subtitle_info,
                                             XCONNTYPE next_xconn_type
                                           );
void SetAdvanceOverrideLanguageToModule(MODULE*self);
STATUS SetOverrideLanguage(MODULE *self);
void ClearAdvanceOverrideLanguageInfo(COMPONENT_TYPE type, XCONNECTION xconnection);
void SetXconnectionToAdvanceOverrideLanguageInfo(XCONNECTION xconnection);
void UpdateSubtitlePidForTranscoding(MODULE *self, USHORT service_id);


STATUS EnquireCurrentAudioIndex(XCONNECTION xconn, MODULE *self, USHORT *audio_index, USHORT service_id);
#ifdef CACHE_OVERRIDE_LANGAUGE_PER_SERVICE
STATUS SetOverrideDataForService( COMPONENT_TYPE component,
                                  SERVICE_REF *service_ref,
                                  COMPONENT_OVERRIDE_TYPE *type,
                                       ISO639 * language,
                                       SUBTITLE_INFO * subtitle_info
                                     );
STATUS GetSubtitleInfoForService( SERVICE_REF *service_ref,
                                  COMPONENT_TYPE component,
                                  SUBTITLE_INFO * subtitle_info
                                );
#endif
#ifdef FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE
STATUS  ResetOverrideAudioDataInFlash(void);

STATUS SetOverrideAudioDataForService(  SERVICE_REF *service_ref,
                                        COMPONENT_OVERRIDE_TYPE *type,
                                        ISO639 *language);
STATUS InitAudioLangDataStruct(void);

STATUS RemoveOverridenAudioLangDataFromStorage(SERVICE_REF *service_ref);

#endif /* FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE */

void SetIEC958AudioSource(DIGITAL_AUDIO_SOURCES iec958_audio_source);
DIGITAL_AUDIO_SOURCES GetIEC958AudioSource(void);
void SetDigitalAudioPortConguration(DEVICE_NO cons_device);

void InitSVMModules (void);
void DisableComponent(CONTEXT *context, COMPONENT_TYPE comp_type);
void EnableComponent(CONTEXT *context, COMPONENT_TYPE comp_type);
#if defined(CDI) && defined(HDTV) && defined(TRUST_EDID_BLOCK_SUPPORT)
void SetAudioPrefBasedOnHDTVCapabilities(DEVICE_NO cons_device);
#endif

BOOLEAN IsPidValidDefault( MODULE *self );
BOOLEAN IsPidValidModule( MODULE *self );
BOOLEAN IsAppComponentControlAllowed(XCONNTYPE conn_type);

void CORE_NotifyCADRMFingerPrintInfo(ULONG xconnection, OVERT_FINGER_PRINT_INFO * cadrm_finger_print_info);
void CORE_NotifyCADRMViewingProblem(ULONG xconnection, ULONG ca_viewing_problem, ULONG drm_license_status);


#ifdef ENABLE_SYNC_AND_GO
STATUS SetTranscodeLanguageInCatalog(XCONNECTION xconn, ISO639 *audio_lang, ISO639 *subtitle_lang);
STATUS SetTranscodeResumeLanguage(XCONNECTION xconn, COMPONENT_TYPE comp_type, LANGUAGE_DATA *lang_data);

#endif /* ENABLE_SYNC_AND_GO */

#ifdef FEATURE_DAI_SDK
STATUS DAIControlCASystem (XCONNECTION xconnection, BOOLEAN to_enable);
#endif /* FEATURE_DAI_SDK */

/*******************************************************************************
 *
 *  Function Name : GetPreferedAudioLanguagePid
 *  Description   : extracts  pid of the Audio stream if any
 *
 *  Parameters    : In: ptr to section, out ptr to audio_pid.
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void GetPreferedAudioLanguagePid(XCONNECTION xconnection, UBYTE *section, USHORT *audio_pid);
STATUS ActionAudioResourceRelease(void);
STATUS ActionAudioResourceReacquire(void);

#endif

