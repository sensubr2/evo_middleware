/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : MOR
*  Task/Module Name : HDTV functionality
*  File Name        : hdtv.h
*  Author           : Rich Meston
*  Originated       : 18/03/2005
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   umeshns  $$Date:   Jun 14 2007 23:20:18  $
*
******************************************************************************/

#ifndef HDTV_H_INCLUDED
#define HDTV_H_INCLUDED

/* Intermodule includes */
#include "ca_core.h"
#include "hdishim_av.h"

#ifdef HDTV_DEBUG
#define MW_LOG_FATAL_ERROR      (0u) /*!< LQ-Q350 fatal error */
#define MW_LOG_ERROR            (1u) /*!< LQ-Q350 error */
#define MW_LOG_WARNING          (2u) /*!< LQ-Q350 warning */
#define MW_LOG_CAUTION          (3u) /*!< LQ-Q350 caution */
#define MW_LOG_NOTICE           (4u) /*!< LQ-Q350 notice */
#define MW_LOG_DEBUG            (5u) /*!< LQ-Q350 debug */
#define MW_LOG_API              (6u) /*!< LQ-Q350 API tracing */
#define MW_LOG_OTHER            (7u) /*!< LQ-Q350 other log */

void CoreHdtvDebug (UBYTE nSeverity, const char* szFunction, const char *msg, ...);

#define HDTV_DBG(x) CoreHdtvDebug x
#else /* !HDTV_DEBUG  */
#define HDTV_DBG(x)
#endif /* HDTV_DEBUG */

typedef struct display_resolution_def {
    USHORT horizontal;
    USHORT vertical;
    BOOLEAN interlaced;
} DISPLAY_RESOLUTION_DEF;

typedef struct refresh_rate_def {
    USHORT refresh_rate_x_100;
} REFRESH_RATE_DEF;

typedef struct frame_rate_def {
    REFRESH_RATE refresh_rate;
    BOOLEAN interlaced;
} FRAME_RATE_DEF;

#define MAX_USER_VIDEO_MODES 32

#define HDMI_VIDEO_MODE_SUPPORTED (1)
#define HDMI_VIDEO_MODE_NOT_SUPPORTED (0)

#define HDCP_FAILURE_RESTRICT_VIDEO_FULLSCALE  (0x80)
#define HDCP_FAILURE_RESTRICT_VIDEO_DOWNSCALE  (0x40)
#define HDCP_FAILURE_RESTRICT_VIDEO_CONSTRAIN  (0x20)


typedef struct decoder_info {
    BOOLEAN valid;
    USHORT decoder_outputs;
    DEVICE_NO decoder_id;
} DECODER_INFO;

typedef struct port_info {
    BOOLEAN EEDID_acquisition_attempted;  /* Indicates that the contents of the structure is valid */
    BOOLEAN enabled;

    /*
    ** When port is enabled, drivers choose initial resolution. This flag is
    ** is used to indicate whether the UI has now overriden this default resolution.
    */
    BOOLEAN resolution_init;

    /* Available video modes for this port */
    VIDEO_MODE_EXT video_modes[MAX_VIDEO_MODES];
    UBYTE num_video_modes;

    /* User specific preferred modes */
    VIDEO_MODE pref_video_modes[MAX_USER_VIDEO_MODES];
    UBYTE num_pref_video_modes;

    /* Resolution Priorities */
    RESOLUTION_PRIORITIES res_priorities[MAX_DISPLAY_RESOLUTIONS];

    /* Native Mode information */
    BOOLEAN native_res;     /* Resolution tracks source video */
    BOOLEAN native_ref;     /* Refresh rate tracks source video */

    /* Currently applied resolution and refresh rate */
    VIDEO_MODE current_video_mode;

    /* Current display mode/aspect ratio for this port */
    ASPECT_RATIOS aspect_ratio;
    DISPLAY_MODE display_mode;

    /*
    ** The mode requested from the API caller - This may not be the current
    ** mode if the logic dictates, but should be used when a video status
    ** change causes re-evalution of video mode
    */
    VIDEO_MODE requested_video_mode;

    /* HDMI or DVI only */
    BOOLEAN connected;    /* Hotplug Event */
    BOOLEAN hdcp_support; /* HDCP supported */
    BOOLEAN hdcp_enabled;   /* HDCP active */
    BOOLEAN hdcp_link_temporary_problem;
    BOOLEAN hdcp_previously_authenticated;
    BOOLEAN downscale_enabled;
    HDI_HDCP_STATUS hdcp_status;
    HDISHIM_HDCP_VER hdcp_version;

    VIDEO_MODE downscaled_mode;

    /* EDID Block Cache */
    UBYTE *edid_block;         /* MAX_EDID_SIZE_IN_BYTES */
    USHORT edid_block_size;
} PORT_INFO;

char *GetVideoModeText(char *temp, VIDEO_MODE mode);
void   HDTVInitialise(void);

/* BEGIN_IRIS_LIVE_FIX_RESCHANGE */
/* PURPOSE: Reselect Audio only on HDMI hotplug not resolution change */
#if defined(FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
void   HDTVUpdateHDMIHotplugStatus(BOOLEAN hotplug_status);
#endif
/* END_IRIS_LIVE_FIX_RESCHANGE */

STATUS HDTVEnablePort(AV_PORT port, BOOLEAN enable);
STATUS HDTVGetFdcaResolution(DISPLAY_RESOLUTION *display_resolution);
BOOLEAN HDTVQryPortAvailable(AV_PORT port);
STATUS HDTVGetDecoderOutputs(DEVICE_NO decoder, USHORT *outputs);
STATUS HDTVGetPortEnabled(AV_PORT port_number, BOOLEAN *port_enabled);
STATUS HDTVGetPortConnected(AV_PORT port_number, BOOLEAN *port_connected);
STATUS HDTVSetPortEnabled(AV_PORT port, BOOLEAN enabled);
void HDTVSetOutputsForDecoder(DEVICE_NO decoder, DECODER_OUTPUT_CAPABILITY *capability);
#ifdef ENABLE_HDR_SUPPORT
void HDTVConfigureHDR(DEVICE_NO dev_no, XCONNECTION xconn);
#endif /* ENABLE_HDR_SUPPORT */
STATUS ActionHDMIDVIHotplug(void *payload);
STATUS ActionSetAVPortResolution(void *payload);
STATUS HDTVSetResolution(DEVICE_NO decoder, AV_PORT port, VIDEO_MODE mode, BOOLEAN called_from_api);
STATUS HDTVSetResolutionRequest(AV_PORT port, VIDEO_MODE mode);
STATUS HDTVGetResolution(DEVICE_NO decoder, AV_PORT port, VIDEO_MODE *mode);
STATUS HDTVSetAspectRatio(DEVICE_NO decoder, AV_PORT port, TV_ASPECT_RATIOS display_type);
STATUS HDTVGetAspectRatio(DEVICE_NO decoder, AV_PORT port, TV_ASPECT_RATIOS *display_type);
STATUS HDTVSetDisplayFormat(DEVICE_NO decoder, AV_PORT port, DISPLAY_MODE display_type);
STATUS HDTVGetDisplayFormat(DEVICE_NO decoder, AV_PORT port, DISPLAY_MODE *display_type);
STATUS HDTVGetAVPortDiagnostics(DEVICE_NO decoder, AV_PORT port, AV_PORT_DIAGS *diagnostics);
void   HDTVResolutionChanged(DEVICE_NO decoder, BOOLEAN resolution_changed,
                             BOOLEAN frame_rate_changed);
BOOLEAN HDTVIsResolutionChangeRequired(DEVICE_NO decoder);
BOOLEAN HDTVCheckAndAcquirePortInfo(AV_PORT port);
STATUS HDTVSetResolutionPriorities(AV_PORT port, DISPLAY_RESOLUTION input_resolution, const RESOLUTION_PRIORITIES *res_priorities);
STATUS HDTVGetVideoMode(AV_PORT port, USHORT mode_number, VIDEO_MODE_EXT *video_mode);
STATUS HDTVGetAVPortHDCPStatus(AV_PORT port, HDCP_STATUS *cp_status);
STATUS HDTVGetVideoModeCount(AV_PORT port, USHORT *mode_count);
STATUS HDTVSetPrefModes(AV_PORT port, USHORT num_video_modes, const VIDEO_MODE *user_video_modes);
STATUS ActionHDTVEEdidTimer(void *payload);
STATUS ActionHDTVHdcpTimer(void *payload);
STATUS ActionHDCPStatus(void *payload);
STATUS ActionCopyProtectionStatus(void *payload);
STATUS ActionHandleEEDIDBlock(void *payload);
STATUS ActionGetEDID(void *payload);
STATUS ActionGetEDIDStatus(void *payload);

STATUS ActionHandleHDTVHdcpEnableFlag(void *payload);

void   HDTVAspectRatioChanged(void);

void SvmVideoModesPopulated(EEDID_DIAGS *eedid);
void SvmExtractEEDIDName(UBYTE *eedid);

/* Short Audio Descriptor and audio support */
USHORT HDTVGetAudioSupport( EDID_AUDIO_FORMAT mode, EDID_SAD *sad );
STATUS AcquireEEDIDBlocks(DEVICE_NO decoder, AV_PORT port);
void HDTVVideoInputWinChange(BOOLEAN full_screen);
STATUS HDTVSetScreenOffset(SHORT horizontal, SHORT vertical);
CA_DISPLAY_RESOLUTION HDTVGetAnalogueResolution(DEVICE_NO decoder);
void HDTVCheckIfHDCPIsRequired(BOOLEAN epg_requires_hdcp);
BOOLEAN HDTVIsNativeModeEnabled(void);
/*Made non static for CoreDiag*/
STATUS GetDisplayResolutionDef(DISPLAY_RESOLUTION display_res, DISPLAY_RESOLUTION_DEF *display_res_def);
/*New functions introduced for CoreDiag */
STATUS HDTVGetAudioModes (ULONG * num, ULONG* audio_modes);
BOOLEAN IsAutoResolutionMatch(DEVICE_NO decoder);

/*These 2 local function are called for new Audio API's*/
STATUS HDTVSetMaxDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT max_audio_delay);
STATUS HDTVSetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay);

STATUS HDTVSetMaxAudioDelay(USHORT max_audio_delay);
STATUS HDTVSetAudioDelay(USHORT audio_delay);


STATUS ActionSetCCICopyProtection(void *payload);
STATUS ActionSetNetflixOutputCopyProtection(void *payload);

STATUS HDTVSetConstrainedImageSize(USHORT horizontal, USHORT vertical);

#ifdef ENABLE_AUTO_EDID_SUPPORT
STATUS HDTVGetEDIDPreferedVideoMode (_out_ VIDEO_MODE *video_mode);
STATUS HDTVGetEDIDPreferedRefreshRate(DISPLAY_RESOLUTION user_pref_resolution, _out_ VIDEO_MODE *video_mode);
#endif

#ifdef ENABLE_CENTER_CUT_MODE
void EnableCenterCutMode(DEVICE_NO decoder);
void DisableCenterCutMode(DEVICE_NO decoder);
void HandleCenterCutMode(void);
void GetCurrentDisplayMode(DISPLAY_MODE *display_mode);
extern BOOLEAN GFX_IsVideoOutputWindowEnabled(void);
#endif /*ENABLE_CENTER_CUT_MODE*/

#ifdef HDTV
STATUS HdtvEEDIDDiagnostics(EEDID_DIAGS *eedid);
BOOLEAN HDTVIsFilmModeEnabled(void);
#endif

/* CORE Internal function for 3D TV support*/
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
HDMI_VIDEO_FORMAT GetHdmiVideoFormat(void);
STATUS ActionSignalling3Dstate(void *payload);
#endif

BOOLEAN GetCCIImageConstrainInfo(void);
BOOLEAN GetHDCPEnableData(void);
void ClearHDCPData(XCONNECTION xconn);

void SetHDCProtocolOrder(XCONNECTION xconn,HDISHIM_HDCP_VER *hdcp_protocol, UBYTE *hdcp_restriction);
void GetHDCPProtocolOrder(HDISHIM_HDCP_VER *hdcp_protocol, UBYTE *hdcp_restriction);
UBYTE GetHDCPRestriction(HDISHIM_HDCP_VER hdcp_protocol);

STATUS HDTVApplyCopyProtection(XCONNECTION xconn);
#ifdef HDTV
STATUS HDTVAvOutputDiag(UBYTE *diag_buffer, USHORT buffer_size);
#endif /*HDTV*/

#ifdef ENABLE_LP64_SUPPORT
STATUS APISetEEDIDPreference(UBYTE  mode);
#endif /* ENABLE_LP64_SUPPORT */

#endif /* ! HDTV_H_INCLUDED */

