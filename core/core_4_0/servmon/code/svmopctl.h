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
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmopctl.h
*  Author              :  John Wood
*  Originated          :  02/12/96 21:53:06
*
*  Description         : Header file for svmopctl.c module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.27  $$Author:   vimaladhithank  $$Date:   Feb 17 2006 17:01:00  $
*
******************************************************************************/

#ifndef SVMOPCTL_HEADER
#define SVMOPCTL_HEADER

/*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
typedef enum video_plane_control
{
    VIDEO_PLANE_ENABLE,  /* control state for enabling video plane */
    VIDEO_PLANE_DISABLE, /* control state for disabling video plane */
    VIDEO_PLANE_FORCE_DISABLE,/* control state for forcibly disabling video plane */
    VIDEO_PLANE_RESTORE  /* control state for setting video plane with state last set by application */
}VIDEO_PLANE_CONTROL;
#endif /* AR_BACKWARD_COMPATIBILITY */

STATUS SetCompositeVideoOutput( CHANNEL_MODE mode, UBYTE channel_number);

STATUS EnquireVideoParameters (VIDEO_CONFIG *vc, XCONNECTION xconnection);

STATUS SetAllowedLineStandards (BOOLEAN allow_625, BOOLEAN allow_525);
STATUS SetDisplayType (TV_ASPECT_RATIOS display_type);

STATUS SetMuteStatus (BOOLEAN mute);
STATUS GetMuteStatus (BOOLEAN *mute);
/* BEGIN_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
/* PURPOSE: For SWESP, Mute AUDIO until FRAME_PRESENTED to avoid audio glitch */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
void SetDecoderForcedMute(BOOLEAN decoder_forced_mute);
#endif
/* END_IRIS_LIVE_SWESP_FIX_MUTE_UNTIL_FRAME */
STATUS GetAudioRouting (AUDIO_ROUTING *ar);
STATUS SetAudioRouting (AUDIO_ROUTING ar);
STATUS CallBleep(UBYTE duration);
STATUS EnquirySTBIdentity(STB_IDENTITY *identity);
STATUS EnquirySTBIdentityEx(STB_IDENTITY_EX *identity_ex);
STATUS EnquireDriverVersion(const UBYTE **driver_version_str);

STATUS GetNvLineStandard(BOOLEAN *allowed_625, BOOLEAN *allowed_525);
STATUS GetLineStandard( BOOLEAN *allowed_625, BOOLEAN *allowed_525 );
STATUS SetDefLineStandard( DEF_LINE_STD def_standard );
STATUS GetNvDefLineStandard( DEF_LINE_STD *def_standard );
STATUS GetDefLineStandard( DEF_LINE_STD *def_standard );

STATUS ActionNewVideoStatus(void *payload);
STATUS ActionNewAudioStatus(void *payload);
STATUS ActionAudioFileCompleted(void *payload);
STATUS ActionNewCompositeStd(void *payload);
STATUS ActionScartPin8Active(void *payload);
STATUS ActionScartPin8Inactive(void *payload);

STATUS GetDefaultVolumeLevels(BYTE *left_level,BYTE *right_level);
STATUS SetDefaultVolumeLevels(BYTE left_level,BYTE right_level);
STATUS GetCurrentVolume (BYTE *left_level,BYTE *right_level);
STATUS SetCurrentVolume (BYTE left_level,BYTE right_level);
void SetCompositeOutputStd(DEF_LINE_STD def_standard);
void EnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance);
void InitialiseVideo(XC_CONSUMER *pcons);
void InitialiseAVOutputControl(void);
void NewVideoStatus(USHORT change_mask, VIDEO_STATUS *video_state, MODULE *video_module);
STATUS ScartSetVideoFormat (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format);
/* Added to send AV Component Error Status to EPG*/
STATUS NotifyAVErrorStatus(MODULE *self, COMPONENT_STATUS status);
BOOLEAN IsResolutionHD( DISPLAY_RESOLUTION resolution );
HDI_STATUS HandleAnalogCopyProtectionAccordingToResolution( DEVICE_NO decoder, DISPLAY_RESOLUTION new_resolution );
STATUS HandleAnalogCopyProtectionBasedOnPortEnable ( DEVICE_NO decoder_id, AV_PORT port, BOOLEAN port_enabled );
BOOLEAN IsResolutionChanged(DEVICE_NO decoder_id, AV_PORT port, DISPLAY_RESOLUTION resolution);
STATUS ActionAnalogCopyProtection(void *payload);

BOOLEAN IsWideScreenSignalingEnabled(void);
void DisableWideScreenSignaling(DEVICE_NO decoder);
STATUS InvalidateCurrentDisplyMode(DEVICE_NO decoder);
HDI_STATUS SetVBIData(TAG xconnection, AV_PORT port, HDI_VBI_DATA* vbi_data_p);
void SetCopyProtection(ULONG xconnection, UBYTE hdcp_info, UBYTE image_constrain_info);
/* For Audio Clip Loop */
STATUS ActionPlayAudioData(void *payload);
STATUS ActionStopAudioData(void *payload);
void CheckAndStopAudioFilePlay(void);
STATUS SetDigitalMuteStatus (BOOLEAN digital_mute);
STATUS GetDigitalMuteStatus (BOOLEAN *digital_mute);

UBYTE MapAPIToDVBDescriptorTag(UBYTE tag);
void SetDefaultVideoStatus(MODULE *video_module);
STATUS ApplyNewDisplaySettings(XCONNECTION xconn);
BOOLEAN GetMVAntiTapingData(void);
void ClearMVAntiTapingData(XCONNECTION xconn);

void SetNetflixAnalogCopyProtection(XCONNECTION xconnection, BOOLEAN is_best_effort_analog, BOOLEAN ypbpr_port_enabled);

#if defined(FEATURE_DAI_SDK)
void ActionClockSyncPrimed(void *payload);
void ActionVideoParamsChanged(void *payload);
#endif

#endif

