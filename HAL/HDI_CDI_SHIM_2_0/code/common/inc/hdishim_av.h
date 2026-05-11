/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  hdishim_av.h
*  Author               :
*  Originated          :  21/2/2012
*
*  Description         :  Implementation of PCM Player module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:
*  $Revision:   1.1  $$Author:   Nagaraj                  $$Date:   Feb 21 2012 19:09:29
*******************************************************************************/
/*
CQ=>ULive01145331-Karaoke changes on SHIM_2.0_MAIN 2.52
CQ=>ULive01279234 ->provide the availability of HDCP support of the sink device to CORE 2.90
CQ=>ULive01461778 ->Changes to support Dolby TB 11 audio level matching across outputs. CI_252
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_278
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01461778-Changes to support Dolby TB 11 audio level matching across outputs. CI_294
CQ=>ULive01926197-Obtain the current original video status information from the video decoder - CI_420
CQ=>ULive01932317 - Implementation of a new function to return the surfaceId for RCE CI_424, CI_425
CQ=>ULive01738313 - Watermarking feature support - CI_0427
CQ=>ULive01952565 - Support For Swipe Key Functionality CI_474(compilation error)
CQ=>ULive01929851 - karaoke -When there is a signal loss, SHIM needs to send new notification to core CI_485
CQ=>ULive02369824 - Interfce to Core to enable and Disbale Blender(HDISHIMEnableVideoport) CI_524_10
CQ=>ULive02391802 -CLONE of 2387661: Shall provide and interface to turn ON or OFF EEDID preferences for selecting the pixe ... CI_577
*/


#ifndef HDISHIM_AV_H
#define HDISHIM_AV_H


typedef enum
{
   /* 0 */ DIGITAL_AUDIO_USER_PREF_PCM,
   /* 1 */ DIGITAL_AUDIO_USER_PREF_AC3,
   /* 2 */ DIGITAL_AUDIO_USER_PREF_AC3_PLUS
} DIGITAL_AUDIO_USER_PREFERNCE;



typedef enum gpio_state
{
    GPIO_LOW,
    GPIO_HIGH
} GPIO_STATE;

typedef enum gpio_device_type
{
    GPRS_RESET_GPIO,
    GPRS_WAKEUP_GPIO,
    GPIO_MAX_DEVICE_TYPE
} GPIO_DEVICE_TYPE;

typedef struct _pcmplayer_desc
{
     DEVICE_NO device_no;/*sound device number*/
     UBYTE pcmPlayerWeight;/*pcm player weight to be mixed with audio decoder output at the audio mixer level */
}PCMPLAYER_DESC;

/*{{{ CORE/HDI changes */
#define MAX_NUM_DECODER     (4)

#define HDI_EV_VIDEO_SWAP_STATUS           (HDI_EV_OFFSET + 0x00FD)
#define HDI_EV_SAT_FRONT_END_NO_SIGNAL          (HDI_EV_OFFSET + 0x00FA)
typedef  struct _PL_VIDEO_SWAP_STATUS

{
     HDI_STATUS     status;
     XCONNECTION    xconn_a;
     XCONNECTION    xconn_b;
} HDI_PL_VIDEO_SWAP_STATUS;

typedef  struct _decoder_context_tag
{
    XCONNECTION xconnection;
    UBYTE       isPrimary;
    UBYTE       no_video_decoders;
    DEVICE_NO   VideoDecoderNr[MAX_NUM_DECODER];
    UBYTE       no_audio_decoders;
    DEVICE_NO   AudioDecoderNr[MAX_NUM_DECODER];
    UBYTE       reserved[64];
} HDI_DECODER_CONTEXT;

typedef enum
{
    HDISHIM_HDCP_NOT_SUPPORTED = 0,
    HDISHIM_HDCP_VER_1_X = 1,
    HDISHIM_HDCP_VER_2_2 = 2,
    HDISHIM_HDCP_MAX_VERSIONS = 3
}HDISHIM_HDCP_VER;

typedef struct
{
    DEVICE_NO   decoder;
    AV_PORT     port_affected;
    HDI_HDCP_STATUS status;
    HDISHIM_HDCP_VER  hdcp_protocol;
} HDISHIM_PL_COPY_PROTECTION_STATUS_XT;

typedef struct
{
    BOOLEAN is_hdcp_supported;
    BOOLEAN is_srm_supported;
    USHORT hdcp_major_ver;
    USHORT hdcp_minor_ver;
} HDISHIM_PL_HDCP_CAPABILITY;


typedef enum hdcp_state_2_2
{
    SHIM_HDCP_H0_NO_RX_ATTACHED,
    SHIM_HDCP_H1_TX_LOW_VALUE_CONTENT,
    SHIM_HDCP_A0_KNOWN_HDCP_CAP_RX,
    SHIM_HDCP_A1_EXCHANGE_Km,
    SHIM_HDCP_A2_LOCALITY_CHECK,
    SHIM_HDCP_A3_EXCHANGE_Ks,
    SHIM_HDCP_A4_TEST_FOR_REPEATER,
    SHIM_HDCP_A5_AUTHENTICATED,
    SHIM_HDCP_A6_WAIT_FOR_RX_ID_LIST,
    SHIM_HDCP_A7_VERIFY_RX_ID_LIST,
    SHIM_HDCP_A8_SEND_RX_ID_LIST_ACK,
    SHIM_HDCP_A9_CSM
} HDCP_STATE_2_2;


typedef union
{
    HDCP_STATE hdcp_1_x_state;
    HDCP_STATE_2_2 hdcp_2_2_state;
}HDCP_STATE_EX;

typedef enum
{
    SHIM_HDMI_SPEC_HDMI_1_0=0x01,
    SHIM_HDMI_SPEC_HDMI_1_1=0x02,
    SHIM_HDMI_SPEC_HDMI_1_2=0x03,
    SHIM_HDMI_SPEC_HDMI_1_2a=0x04,
    SHIM_HDMI_SPEC_HDMI_1_3=0x05,
    SHIM_HDMI_SPEC_HDMI_1_3a=0x06,
    SHIM_HDMI_SPEC_HDMI_1_4 = 0x07,
    SHIM_HDMI_SPEC_HDMI_1_4a= 0x08,
    SHIM_HDMI_SPEC_HDMI_1_4b = 0x09,
    SHIM_HDMI_SPEC_HDMI_2_0 =0x0A
}HDISHIM_HDMI_VER;


typedef enum{
SHIM_HDMI_COLOUR_DEPTH_8 = 0x01,
SHIM_HDMI_COLOUR_DEPTH_10 =0x02,
SHIM_HDMI_COLOUR_DEPTH_12  =0x04,
SHIM_HDMI_COLOUR_DEPTH_16 =0x08
}HDISHIM_COLOUR_DEPTH;


typedef enum
{
    SHIM_HDMI_PROTOCOL_DVI = 1,
    SHIM_HDMI_PROTOCOL_HDMI = 2
}HDISHIM_HDMI_PROTOCOL;

typedef enum
{
    SHIM_HDMI_CEC_ENABLE,           /* Controls user policy for CEC master enable */
    SHIM_HDMI_CEC_ONE_TOUCH_ENABLE, /* Controls user policy for One Touch Play enable */
    SHIM_HDMI_CEC_UNDEFINED         /* Invalid / sentinel value */
} HDISHIM_HDMI_CEC_CONTROL_TYPE;

/*  definitions for pixel format. */
#define SHIM_HDMI_PIXEL_FORMAT_RGB         (0x10U)
#define SHIM_HDMI_PIXEL_FORMAT_YCbCr422    (0x20U)
#define SHIM_HDMI_PIXEL_FORMAT_YCbCr444    (0x40U)
#define SHIM_HDMI_PIXEL_FORMAT_YCbCr420    (0x80U)

typedef struct
{
    HDISHIM_HDMI_VER version;
    HDISHIM_HDMI_PROTOCOL protocol;
    HDISHIM_COLOUR_DEPTH colour_depth;
    UBYTE pixelformat;
}HDISHIM_HDMI_PortConfig;


typedef struct
{
    UBYTE bit8PixFmts;
    UBYTE bit10PixFmts;
    UBYTE bit12PixFmts;
    UBYTE bit16PixFmts;

}HDISHIM_HDMI_PixelFormats;

typedef struct hdmi_diag
{
    HDISHIM_HDMI_PixelFormats *tv;
    USHORT  num_tv;
    HDISHIM_HDMI_PixelFormats *drv;
    USHORT  num_drv;
    ULONG hdmi_version;
    ULONG hdcp_version;
    BOOLEAN eedid_preference;
    BOOLEAN edid_retrieval;
    BOOLEAN hdcp_enabled;
    BOOLEAN hdcp_encrypted;
    BOOLEAN hdcp_requested;
    BOOLEAN hdcp_failed;
    HDISHIM_HDCP_VER hdcp_version_tv;
    HDISHIM_HDCP_VER hdcp_protocol_list_mw[HDISHIM_HDCP_MAX_VERSIONS];
    HDISHIM_HDCP_VER curr_hdcp_protocol;
    HDI_HDMI_VIC ext_video_code;
    UBYTE video_code;
    UBYTE pixel_format;                            /*  HDMI Pixel Format */
    UBYTE colour_depth;

}HDI_SHIM_HDMI_DIAG;

#define DECODER_FEATURE_4K 0x00000001

typedef struct decoder_device_cap
{
    ULONG features;

}HDISHIM_DECODER_DEVICE_CAP;

/* HDR DRM InfoFrame Insertion Mechanism definitions. */
#define HDMI_HDR_SIGNALLING_NONE     (0x00000000U)
#define HDMI_HDR_SIGNALLING_HDR10    (0x00000001U)
#define HDMI_HDR_SIGNALLING_HLG      (0x00000002U)

typedef struct video_hdr_params
{
    XCONNECTION  xconn;
    UBYTE        VUI_transferChar; /* VUI Transfer Characteristics */
    UBYTE        SEI_prefTransferChar; /* SEI Preferred Transfer Characteristics */
} VIDEO_HDR_PARAMS;

HDI_STATUS  HDISwapVideo(DEVICE_NO decoder_a, DEVICE_NO decoder_b);
HDI_STATUS  HDISetDecoderContext(DEVICE_NO decoder, HDI_DECODER_CONTEXT *decoder_context);
HDI_STATUS HDISHIMGetDecoderDeviceCapability (DEVICE_NO decoder, HDISHIM_DECODER_DEVICE_CAP *capability);


HDI_STATUS HDISHIM_EnablePCMMixing(DEVICE_NO dev_no,BOOLEAN enable);
HDI_STATUS HDISHIM_SetPcmSilenceThreshold(DEVICE_NO dev_no,BYTE threshold);
HDI_STATUS HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(DEVICE_NO dev_no,PCMPLAYER_DESC  pcmplayer_list);
extern HDI_STATUS CORESetPnPAudioPitchInfo(DEVICE_NO dev_no,ULONG pitch);
HDI_STATUS HDISHIM_GetSinkHDCPSupport(DEVICE_NO decoder, AV_PORT port,BOOLEAN *is_hdcp_supported);
HDI_STATUS  HDISHIM_SetDigitalAudioOutputPreference(DEVICE_NO decoder,DIGITAL_AUDIO_OUTPUT output_device ,DIGITAL_AUDIO_USER_PREFERNCE output_preference);
HDI_STATUS  HDISHIM_SetEncodingType(DEVICE_NO decoder,ULONG encodingFormat);
HDI_STATUS HDISHIM_ControlGPIODevice(GPIO_DEVICE_TYPE device, GPIO_STATE state);
HDI_STATUS HDISHIM_GetOrgVideoStatusXt (DEVICE_NO decoder, VIDEO_STATUS *v_status_p);
HDI_STATUS HDISHIM_GetVideoHDRParams(DEVICE_NO decoder,VIDEO_HDR_PARAMS * v_hdr_params_p);
HDI_STATUS SHIM_GetVideoSurfaceID(DEVICE_NO decoder, UBYTE *surface_id);
HDI_STATUS HDISHIMEnableVideoport(AV_PORT port, BOOLEAN enable);
HDI_STATUS HDISHIM_HDMICEC_Control(HDISHIM_HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                                   BOOLEAN hdmi_cec_control_state);


HDI_STATUS HDISHIM_EnableWatermarkingContent(DEVICE_NO decoder, BOOLEAN enabled);
/* _shim_WatermarkPayload structure */
typedef struct _shim_WatermarkPayload
{
  UBYTE   high;
  ULONG  low;
} SHIM_WATERMARK_PAYLOAD;

HDI_STATUS HDISHIM_SetWatermarkingPayload(SHIM_WATERMARK_PAYLOAD* pstPayload);

/*! \brief Structure for HDISHIM_GetHDMICecDiagInfo API */
typedef struct hdmi_cec_diag_info {
    ULONG cec_opcode;
    ULONG cec_write_error_status;
} HDMI_CEC_DIAG_INFO;

/* Shall return NOT_OK,  if HDMI device is not reserved */
HDI_STATUS HDISHIM_GetHDMIPortConfig(DEVICE_NO decoder, AV_PORT port, HDISHIM_HDMI_PortConfig *hdmi_status);
HDI_STATUS HDISHIM_GetHDCPStatusXtEx (DEVICE_NO decoder, AV_PORT port, HDCP_STATE_EX *xmit_state, USHORT *bstatus, BOOLEAN *copy_protected, HDISHIM_HDCP_VER  *hdcp_ver);
HDI_STATUS HDISHIM_GetStbHDRCaps(UBYTE *stbHdrCaps);
HDI_STATUS HDISHIM_GetDisplayDeviceHDRCaps(UBYTE *displayHdrCaps);
HDI_STATUS HDISHIM_ConfigureHDRSignalling (DEVICE_NO decoder, ULONG *hdrSupport);
HDI_STATUS HDISHIM_GetSinkHDCPSupportEx(DEVICE_NO decoder, AV_PORT port, HDISHIM_HDCP_VER *sink_hdcp_ver);
HDI_STATUS HDISHIM_SetHDCPProtocolOrder (HDISHIM_HDCP_VER *hdcp_protocol_list);
HDI_STATUS HDISHIM_SetEEDIDPreference(UBYTE  enable);
HDISHIM_HDCP_VER HDISHIM_CurrHDCPProtocol(void);

HDI_STATUS HDISHIM_GetHDMIOutputDiag(DEVICE_NO decoder, HDI_SHIM_HDMI_DIAG *diag);

HDI_STATUS HDISHIM_BlenderZlistPIPOverOSD( BOOLEAN enable );

HDI_STATUS HDISHIM_GetHDMICecDiagInfo(HDMI_CEC_DIAG_INFO* p_diag_info);

#ifdef ENABLE_TEVEL_SENSOR
void CoreSendHDCPStatus(HDI_HDCP_STATUS hdi_hdcp_status);
#endif
#ifdef ENABLE_SECURE_DATA
void CoreSendEDIDStatus(USHORT edid_status);
#endif /* ENABLE_TEVEL_SENSOR */

#endif
