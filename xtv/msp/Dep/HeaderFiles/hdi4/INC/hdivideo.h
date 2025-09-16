/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdivideo.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   jhoonshin  $$Date:   Mar 02 2009 12:42:48  $
*
******************************************************************************/

#ifndef _HDIVIDEO_H
#define _HDIVIDEO_H


typedef enum video_state
{
    VIDEO_RUNNING  = 0,
    VIDEO_STOPPED  = 1,
    VIDEO_ERROR    = 2,
    VIDEO_DESCRAMBLE_FAILED=3
} VIDEO_STATE;

/* defined in type.h  as these parameters are used by Application
typedef enum aspect_ratios
typedef enum frame_rates
*/

typedef struct video_status
{
    VIDEO_STATE   state;
    USHORT        horz_size;
    USHORT        vert_size;
    ASPECT_RATIOS pel_aspect_ratio;
    FRAME_RATES   frame_rate;
    BOOLEAN       line_std_allowed;
} VIDEO_STATUS;

/* macrovision array sizes */
#define MACROVISION_V6_SIZE     15
#define MACROVISION_V7_SIZE     18

typedef enum anti_taping_methods
{
    MACROVISION_V6  = 0,
    MACROVISION_V7  = 1,
    PRESET_PSP_ONLY = 4,                /* PSP only (Pseudo-Sync Pulses) */
    PRESET_PSP_2_LINE_CB = 5,   /* PSP and 2-line colour split burst */
    PRESET_PSP_4_LINE_CB =6     /* PSP and 4-line colour split burst */

} ANTI_TAPING_METHODS;

typedef struct anti_taping_params
{
    ANTI_TAPING_METHODS anti_taping_id;
    union
    {
        UBYTE macrovision_data_version_6[MACROVISION_V6_SIZE];
        UBYTE macrovision_data_version_7[MACROVISION_V7_SIZE];
    } parameters;
} ANTI_TAPING_PARAMS;

/* defined in type.h  as these parameters are used by Application
typedef enum video_stop_modes
typedef enum tv_aspect_ratios
typedef enum ttxt_modes
*/

typedef enum av_port
{
    DVI = 0,
    HDMI = 1,
    RGBHV = 2,
    YPrPb = 3,
    SD = 4
} AV_PORT;

typedef enum video_user_data
{
    VIDEO_USER_DATA_1 = 1,
    VIDEO_USER_DATA_2 = 2,
    VIDEO_USER_DATA_3 = 3
} VIDEO_USER_DATA;

typedef struct video_user_data_buffer
{
    PACKET_TRANSFER_PARAMS pict_coding_ext;
    PACKET_TRANSFER_PARAMS user_data;
} VIDEO_USER_DATA_BUFFER;

/* HDMI/DVI etc */


#define DVI_PORT_BIT    (1 << DVI)
#define HDMI_PORT_BIT   (1 << HDMI)
#define RGBHV_PORT_BIT  (1 << RGBHV)
#define YPrPb_PORT_BIT  (1 << YPrPb)
#define SD_PORT_BIT     (1 << SD)


typedef struct decoder_output_capability
{
    USHORT capability;
} DECODER_OUTPUT_CAPABILITY;

typedef struct hd_resolution
{
    USHORT horizontal;
    USHORT vertical;
    USHORT scan_rate;
} HD_RESOLUTION;

typedef enum video_scan_mode
{
    PROGRESSIVE = 0,
    INTERLACED  = 1
} VIDEO_SCAN_MODE;

typedef enum hdcp_state
{
    HDCP_H0_NO_RX_ATTACHED,
    HDCP_H1_READ_EDID,
    HDCP_H2_XMIT_DVI,
    HDCP_H3_XMIT_HDMI,
    HDCP_A0_WT_4_ACTIVE_RX,
    HDCP_A1_EXCHANGE_KSV,
    HDCP_A2_COMPUTATIONS,
    HDCP_A3_VALIDATE_RECEIVER,
    HDCP_A4_AUTHENTICATED,
    HDCP_A5_LINK_INTEGRITY_CHECK,
    HDCP_A6_TEST_FOR_REPEATER,
    HDCP_A8_WAIT_FOR_READY,
    HDCP_A9_READ_KSV_LIST
} HDCP_STATE;

#define NO_INPUT_WINDOW   16
#define NO_OUTPUT_WINDOW  17
#define NO_PAN_VALUE      18

typedef enum
{
    HDI_HDCP_AUTHENTICATE_ERROR,
    HDI_HDCP_OK,
    HDI_HDCP_RX_NO_HDCP_SUPPORT,
    HDI_HDCP_RX_BKSV_ERROR,
    HDI_HDCP_RX_BKSV_REVOKED,
    HDI_HDCP_TX_AKSV_ERROR,
    HDI_HDCP_REPEATER_AUTHENTICATE_ERROR,
    HDI_HDCP_LINK_FAILURE,
    HDI_HDCP_RX_DEVICES_EXCEEDED,
    HDI_HDCP_REPEATER_DEPTH_EXCEEDED,
    HDI_HDCP_NOT_ENOUGH_MEM,
    HDI_HDCP_NO_AUTHENTICATED_LINK,
    HDI_HDCP_REPEATER_FIFO_NOT_READY
} HDI_HDCP_STATUS;

typedef enum hdi_vbi_type
{
    HDI_VBI_CGMS = 0,
    HDI_VBI_WSS = 1
} HDI_VBI_TYPE;

typedef struct cgms_info
{
    UBYTE cgms;     /*value from zero to three for CGMS bits*/
    UBYTE aps;      /*value from zero to three for APS bits*/
} CGMS_INFO;

typedef struct hdi_vbi_data
{
    HDI_VBI_TYPE    vbi_type;
    BOOLEAN         control;
    union
    {
        CGMS_INFO *cgms_p;
        ULONG     Reserved;
    } vbi_info;
}HDI_VBI_DATA;

typedef enum rca_output_mode {
    RGB       = 0,
    YPBPR = 1
} RCA_OUTPUT_MODE;

typedef enum hd_output_standard {
    P_1080 = 0,
    I_1080 = 1,
    P_720  = 2,
    P_480  = 3,
    I_480  = 4
}HD_OUTPUT_STANDARD;

typedef enum
{
    HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00     = 0x01,
    HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_01     = 0x02,
    HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_10     = 0x04,
    HDI_HDMI_3D_EXT_HORIZ_SUB_SAMPLE_11     = 0x08,
    HDI_HDMI_3D_EXT_QUINCUNX_ODD_L_ODD_R    = 0x10,
    HDI_HDMI_3D_EXT_QUINCUNX_ODD_L_EVEN_R   = 0x20,
    HDI_HDMI_3D_EXT_QUINCUNX_EVEN_L_ODD_R   = 0x40,
    HDI_HDMI_3D_EXT_QUINCUNX_EVEN_L_EVEN_R  = 0x80
} HDI_HDMI_3D_EXT_DATA;
  
typedef enum
{
    HDI_HDMI_3D_STRUCTURE_FRAME_PACKING         = 0x01,
    HDI_HDMI_3D_STRUCTURE_FIELD_ALTERNATIVE     = 0x02,
    HDI_HDMI_3D_STRUCTURE_LINE_ALTERNATIVE      = 0x04,
    HDI_HDMI_3D_STRUCTURE_SIDE_BY_SIDE_FULL     = 0x08,
    HDI_HDMI_3D_STRUCTURE_L_DEPTH               = 0x10,
    HDI_HDMI_3D_STRUCTURE_L_DEPTH_GFX_GFX_DEPTH = 0x20,
    HDI_HDMI_3D_STRUCTURE_TOP_AND_BOTTOM        = 0x40,
    HDI_HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF     = 0x80
} HDI_HDMI_3D_STRUCTURE;

typedef enum
{
    HDI_HDMI_VIC_4Kx2K_30Hz       = 0x01,
    HDI_HDMI_VIC_4Kx2K_25Hz       = 0x02,
    HDI_HDMI_VIC_4Kx2K_24Hz       = 0x04,
    HDI_HDMI_VIC_4Kx2K_24Hz_SMPTE = 0x08
} HDI_HDMI_VIC;

typedef enum
{
    HDI_HDMI_BASIC_VIDEO_FORMAT     =  0x00, 
    HDI_HDMI_EXTENDED_VIDEO_FORMAT  =  0x01, 
    HDI_HDMI_3D_VIDEO_FORMAT        =  0x02  
} HDI_HDMI_VIDEO_FORMAT;

typedef struct 
{
    HDI_HDMI_VIDEO_FORMAT hdmi_video_format; 
    HDI_HDMI_3D_STRUCTURE hdmi_3d_structure; 
    HDI_HDMI_3D_EXT_DATA  hdmi_3d_ext_data; 
    HDI_HDMI_VIC          hdmi_vic;    
} HDI_HDMI_VSI_CONFIG;

#define HDMI_SPD_DEVICE_TYPE_UNKNOWN                     (0x00)
#define HDMI_SPD_DEVICE_TYPE_DIGITAL_STB                 (0x01)
#define HDMI_SPD_DEVICE_TYPE_DVD_PLAYER                  (0x02)
#define HDMI_SPD_DEVICE_TYPE_D_VHS                       (0x03)
#define HDMI_SPD_DEVICE_TYPE_HDD_VIDEO_RECORDER          (0x04)
#define HDMI_SPD_DEVICE_TYPE_DVC                         (0x05)
#define HDMI_SPD_DEVICE_TYPE_DSC                         (0x06)
#define HDMI_SPD_DEVICE_TYPE_VIDEO_CD                    (0x07)
#define HDMI_SPD_DEVICE_TYPE_GAME                        (0x08)
#define HDMI_SPD_DEVICE_TYPE_PC_GENERAL                  (0x09)
#define HDMI_SPD_DEVICE_TYPE_BLU_RAY_DISC                (0x0A)
#define HDMI_SPD_DEVICE_TYPE_SUPER_AUDIO_CD              (0x0B)

typedef struct 
{
    UBYTE vendor_name[8];
    UBYTE product_description[16];
    UBYTE source_info;
}HDI_HDMI_SPD_INFO;

extern HDI_STATUS COREVideoFrameTick (void);    /* This function is no longer supported */
extern HDI_STATUS CORESetTimeCode(ULONG time_code);
extern HDI_STATUS COREVideoFieldFrameTickXt(const USHORT num_args,
                                            DEVICE_NO device_no,
                                            BOOLEAN frame,
                                            const UBYTE *AVC_string_p,
                                            ...);
extern HDI_STATUS CORERequestVideoUserDataTransferXt(DEVICE_NO decoder,
                                                     VIDEO_USER_DATA user_field,
                                                     USHORT pict_length,
                                                     USHORT ud_length,
                                                     VIDEO_USER_DATA_BUFFER *buffer_params_p);
extern HDI_STATUS COREVideoUserDataTransferredXt(DEVICE_NO decoder,
                                                 VIDEO_USER_DATA user_field);
extern HDI_STATUS CORERequestLine21DataTransferXt(DEVICE_NO tuner,
                                                  USHORT length,
                                                  PACKET_TRANSFER_PARAMS *buffer_params_p);
extern HDI_STATUS CORELine21DataTransferredXt(DEVICE_NO tuner);

extern HDI_STATUS HDIStartVideoXt (DEVICE_NO decoder);
extern HDI_STATUS HDIStopVideoXt (DEVICE_NO decoder,
                                  VIDEO_STOP_MODES video_stop_mode);
extern HDI_STATUS HDISetDefaultStopModeXt (VIDEO_STOP_MODES video_stop_mode);
extern HDI_STATUS HDIGetVideoStatusXt (DEVICE_NO decoder, VIDEO_STATUS *v_status_p);
extern HDI_STATUS HDISetAllowedLineStandards (BOOLEAN allow_625,
                                              BOOLEAN allow_525);
extern HDI_STATUS HDISetInputVideoWindowXt (DEVICE_NO decoder, USHORT pan_horz,
                                            USHORT pan_vert,
                                            USHORT width,
                                            USHORT height);
extern HDI_STATUS HDISetOutputVideoWindowXt (DEVICE_NO decoder, USHORT x,
                                             USHORT y,
                                             USHORT width,
                                             USHORT height);
extern HDI_STATUS HDIMoveOutputVideoWindowXt (DEVICE_NO decoder, USHORT x,
                                              USHORT y,
                                              USHORT width,
                                              USHORT height,
                                              USHORT steps );
extern HDI_STATUS HDIEnableIOVideoWindowsXt (DEVICE_NO decoder,
                                             BOOLEAN input_enable,
                                             BOOLEAN output_enable);
extern HDI_STATUS HDISetHDInputVideoWindowXt (DEVICE_NO decoder,
                                              AV_PORT port,
                                              USHORT pan_horz,
                                              USHORT pan_vert,
                                              USHORT width,
                                              USHORT height);
extern HDI_STATUS HDISetHDOutputVideoWindowXt (DEVICE_NO decoder,
                                               AV_PORT port,
                                               USHORT x,
                                               USHORT y,
                                               USHORT width,
                                               USHORT height);
extern HDI_STATUS HDIMoveHDOutputVideoWindowXt (DEVICE_NO decoder,
                                                AV_PORT port,
                                                USHORT x,
                                                USHORT y,
                                                USHORT width,
                                                USHORT height,
                                                USHORT steps);
extern HDI_STATUS HDIEnableHDIOVideoWindowsXt (DEVICE_NO decoder,
                                               AV_PORT port,
                                               BOOLEAN input_enable,
                                               BOOLEAN output_enable);
extern HDI_STATUS HDISetTVAspectRatio (TV_ASPECT_RATIOS TV_display);
extern HDI_STATUS HDISetTVAspectRatioXt (DEVICE_NO decoder, TV_ASPECT_RATIOS TV_display);
extern HDI_STATUS HDIEnableLetterboxModeXt (DEVICE_NO decoder,
                                            BOOLEAN letterbox_mode);
extern HDI_STATUS HDIEnablePillarBoxModeXt (DEVICE_NO decoder,
                                            BOOLEAN pillarbox_mode);
extern HDI_STATUS HDISetManualPanXt (DEVICE_NO decoder, UBYTE pan);
extern HDI_STATUS HDIEnableManualPanningXt (DEVICE_NO decoder, BOOLEAN manual_pan);
extern HDI_STATUS HDIEnableVideoPlaneXt (DEVICE_NO decoder, BOOLEAN video_plane_enabled);
extern HDI_STATUS HDISetVideoPlaneFadeXt (DEVICE_NO decoder, UBYTE video_transparency);
extern HDI_STATUS HDIEnableFrameTick (BOOLEAN frame_tick_enabled);
extern HDI_STATUS HDISetBackgroundXt (DEVICE_NO decoder, YUV_COLOUR *colour_p);
extern HDI_STATUS HDISetVideoStandard (VIDEO_STANDARDS standard);
extern HDI_STATUS HDIEnableVideoXt (DEVICE_NO decoder, BOOLEAN video_enabled);
extern HDI_STATUS HDIEnableSyncs (BOOLEAN syncs_enabled);
extern HDI_STATUS HDISetAntiTapingParams (ANTI_TAPING_PARAMS *anti_taping_p);
extern HDI_STATUS HDISetAnalogueCopyProtectionXt(DEVICE_NO decoder,
                                                 AV_PORT port,
                                                 ANTI_TAPING_PARAMS *anti_taping_p);
extern HDI_STATUS HDIPreventTaping (BOOLEAN taping_prevented);
extern HDI_STATUS HDIPreventTapingXt (DEVICE_NO decoder,
                                      AV_PORT port,
                                      BOOLEAN taping_prevented);
extern HDI_STATUS HDISetTeletextMode (TTXT_MODES ttxt_mode);
extern HDI_STATUS HDIEnableVideoUserDataXt(DEVICE_NO decoder,
                                           VIDEO_USER_DATA user_field,
                                           BOOLEAN pict_code_ext);
extern HDI_STATUS HDIDisableVideoUserDataXt(DEVICE_NO decoder,
                                            VIDEO_USER_DATA user_field);
extern HDI_STATUS HDIEnableLine21DataExtractionXt(DEVICE_NO tuner);
extern HDI_STATUS HDIDisableLine21DataExtractionXt(DEVICE_NO tuner);
extern HDI_STATUS HDISetLine21DataModeXt(DEVICE_NO tuner, LINE_21_MODES mode);
extern HDI_STATUS HDISetClosedCaptioningModeXt(DEVICE_NO decoder, BOOLEAN captioning_state);
extern HDI_STATUS HDISetVBIXt(DEVICE_NO decoder, AV_PORT port, HDI_VBI_DATA *vbi_data_p);

/* HDTV functions */
extern HDI_STATUS CORESetDecoderOutputXt (DEVICE_NO decoder,
                                          DECODER_OUTPUT_CAPABILITY *capability);
extern HDI_STATUS CORERequestEEDIDBufferXt (USHORT length, void **buffer);
extern HDI_STATUS COREReceivedEEDID (USHORT length, void *buffer);
extern HDI_STATUS HDIReserveHDPortXt (DEVICE_NO decoder, AV_PORT port, BOOLEAN reserve);
extern HDI_STATUS HDISetHDResolutionXt (DEVICE_NO decoder,
                                        AV_PORT port,
                                        HD_RESOLUTION *resolution,
                                        VIDEO_SCAN_MODE scan_mode);
extern HDI_STATUS HDISetHDTVAspectRatioXt (DEVICE_NO decoder,
                                           AV_PORT port,
                                           ASPECT_RATIOS ratio);
extern HDI_STATUS HDIEnableHDLetterPillarboxXt (DEVICE_NO decoder,
                                                AV_PORT port,
                                                BOOLEAN letterbox_mode,
                                                BOOLEAN pillarbox_mode);
extern HDI_STATUS HDIGetHDVideoStatusXt (DEVICE_NO decoder,
                                         AV_PORT port,
                                         HD_RESOLUTION *resolution,
                                         ASPECT_RATIOS *aspect_ratio,
                                         VIDEO_SCAN_MODE *scan_mode);
extern HDI_STATUS HDIGetEEDIDBlockXt (DEVICE_NO decoder, AV_PORT port, USHORT block_number);
extern HDI_STATUS HDIEnableHDCPXt (DEVICE_NO decoder, AV_PORT port);
extern HDI_STATUS HDIDisableHDCPXt (DEVICE_NO decoder, AV_PORT port);
extern HDI_STATUS HDIGetHDCPStatusXt (DEVICE_NO decoder,
                                      AV_PORT port,
                                      HDCP_STATE *xmit_state,
                                      USHORT *bstatus,
                                      BOOLEAN *copy_protected);
extern HDI_STATUS HDISendSRMList (void *srm, ULONG size);
extern HDI_STATUS HDIConstrainHDImageSizeXt(DEVICE_NO decoder,
                                            AV_PORT port,
                                            BOOLEAN constrain);

/* This function is deprecated, which is replaced by HDISetHDConstrainedImageSizeXt */
extern HDI_STATUS HDISetHDConstrainedImageSize(USHORT horizontal,USHORT vertical); 
extern HDI_STATUS HDISetHDConstrainedImageSizeXt(DEVICE_NO decoder, 
                                                 AV_PORT port, 
                                                 USHORT horizontal, 
                                                 USHORT vertical);
extern HDI_STATUS HDISetHDMISpd (DEVICE_NO decoder, 
                                 HDI_HDMI_SPD_INFO *hdmi_spd_info_p);
extern HDI_STATUS HDIConfigureHDMIVsi (DEVICE_NO decoder,
                                       HDI_HDMI_VSI_CONFIG *vsi_config_p);

#endif /* #ifndef _HDIVIDEO_H */

