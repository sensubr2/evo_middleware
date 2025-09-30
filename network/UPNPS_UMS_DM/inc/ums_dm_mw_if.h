/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  UMS DM - MW Interface
*  File Name           :  ums_dm_mw_if.h
*  Author              :  Thinesh kumar P
*  Originated          :  12/02/2013
*
*  Description         :  Header file for the Interfacing between UMS DM & MW
*                      :
******************************************************************************/

#ifndef UMS_DM_MW_IF_INCLUDED
#define UMS_DM_MW_IF_INCLUDED

/* Features supported by UMS DM */
#define UMS_DM_FEATURE_CONTENT_STREAMING             0x01
#define UMS_DM_FEATURE_SYNC_AND_GO                   0x02

/* Transcoder device output bit rate control  */
typedef enum transcoder_prof_bit_rate
{
    TRANSCODER_PROF_BIT_RATE_CONSTANT       = 0x00000001,
    TRANSCODER_PROF_BIT_RATE_VARIABLE       = 0x00000002

}TRANSCODER_PROF_BIT_RATE;

/* Transcoder output container formats */
typedef enum _transcoder_prof_muxer_container_types
{
    TRANSCODER_PROF_MUXER_CONTAINER_TYPE_MPEG2_TS       = 0x00000001U

}TRANSCODER_PROF_MUXER_CONTAINER_TYPE;

/* Transcoder video encoder output formats */
typedef enum _transcoder_prof_video_encoding_format
{
    TRANSCODER_PROF_VIDEO_ENCODING_FORMAT_MPEG2         = 0x00000002,
    TRANSCODER_PROF_VIDEO_ENCODING_FORMAT_MPEG4_AVC     = 0x00000004

}TRANSCODER_PROF_VIDEO_ENCODING_FORMAT;

/* Transcoder audio encoder output formats */
typedef enum _transcoder_prof_audio_encoding_format
{
    TRANSCODER_PROF_AUDIO_ENCODING_MPEG_ISO             = 0x00000001,
    TRANSCODER_PROF_AUDIO_ENCODING_AAC_ADTS             = 0x00000002,
    TRANSCODER_PROF_AUDIO_ENCODING_AAC_LOAS             = 0x00000004

}TRANSCODER_PROF_AUDIO_ENCODING_FORMAT;

/* Transcoder aspect ratio */
typedef enum _transcoder_prof_display_aspect_ratio
{
    TRANSCODER_PROF_DISPLAY_ASPECT_RATIO_1_1      = 0x00000001,
    TRANSCODER_PROF_DISPLAY_ASPECT_RATIO_4_3      = 0x00000002,
    TRANSCODER_PROF_DISPLAY_ASPECT_RATIO_16_9     = 0x00000004
}TRANSCODER_PROF_DISPLAY_ASPECT_RATIO;


/* Transcoder VideoFrame Rates */
typedef enum _transcoder_prof_video_frame_rate
{
    TRANSCODER_PROF_FRAME_RATE_23_976             = 0x00000001,
    TRANSCODER_PROF_FRAME_RATE_24                 = 0x00000002,
    TRANSCODER_PROF_FRAME_RATE_25                 = 0x00000004,
    TRANSCODER_PROF_FRAME_RATE_29_97              = 0x00000008,
    TRANSCODER_PROF_FRAME_RATE_30                 = 0x00000010,
    TRANSCODER_PROF_FRAME_RATE_50                 = 0x00000020,
    TRANSCODER_PROF_FRAME_RATE_59_94              = 0x00000040,
    TRANSCODER_PROF_FRAME_RATE_60                 = 0x00000080,
    TRANSCODER_PROF_FRAME_RATE_7_493              = 0x00000100,
    TRANSCODER_PROF_FRAME_RATE_10                 = 0x00000200,
    TRANSCODER_PROF_FRAME_RATE_11_988             = 0x00000400,
    TRANSCODER_PROF_FRAME_RATE_12                 = 0x00000800,
    TRANSCODER_PROF_FRAME_RATE_12_5               = 0x00001000,
    TRANSCODER_PROF_FRAME_RATE_14_985             = 0x00002000,
    TRANSCODER_PROF_FRAME_RATE_15                 = 0x00004000,
    TRANSCODER_PROF_FRAME_RATE_20                 = 0x00008000
}TRANSCODER_PROF_VIDEO_FRAME_RATE;
/* PVR Container  */
typedef enum ums_dm_pvr_uri_type
{
    UMS_DM_PVR_URI_TYPE_INVALID = 0x00000000,
    UMS_DM_PVR_URI_TYPE_FILE = 0x00000001,
    UMS_DM_PVR_URI_TYPE_ARA = 0x00000002,
    UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING = 0x00000004,
    UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER = 0x00000008

}UMS_DM_PVR_URI_TYPE;
typedef enum ums_dm_tuner_uri_type
{
    UMS_DM_TUNER_URI_TYPE_INVALID = 0x00000000,
    UMS_DM_TUNER_URI_TYPE_SERVICE = 0x00000001,
    UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE = 0x00000002,
    UMS_DM_TUNER_URI_TYPE_SERVICE_STREAMING = 0x00000004,
    UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE_STREAMING = 0x00000008,
    UMS_DM_TUNER_URI_TYPE_LIVE_STREAMING = UMS_DM_TUNER_URI_TYPE_SERVICE_STREAMING | UMS_DM_TUNER_URI_TYPE_ALTERNATE_SERVICE_STREAMING,

}UMS_DM_TUNER_URI_TYPE;

/* UMS DM Container Types */
typedef enum _ums_dm_container_type
{
    UMS_DM_CONTAINER_TYPE_NONE,
    UMS_DM_CONTAINER_TYPE_EPG,
    UMS_DM_CONTAINER_TYPE_PVR,
    UMS_DM_CONTAINER_TYPE_TUNER,
    UMS_DM_CONTAINER_TYPE_MAX

}UMS_DM_CONTAINER_TYPE;

/* Recorded Content streaming uri extract */
typedef struct ums_dm_content_streaming_uri_extract
{
    ULONG    profile_id;
    ULONG    program_id;

}UMS_DM_CONTENT_STREAMING_URI_EXTRACT;

/* Content transfer uri extract */
typedef struct ums_dm_content_transfer_uri_extract
{
    ULONG    program_id;

}UMS_DM_CONTENT_TRANSFER_URI_EXTRACT;

typedef struct ums_dm_live_streaming_uri_extract
{
    ULONG    profile_id;
	USHORT	 ser_id;
	USHORT	 nw_id;
	USHORT	 ts_id;
}UMS_DM_LIVE_STREAMING_URI_EXTRACT;
typedef union ums_dm_uri_extract_union
{
    UMS_DM_CONTENT_STREAMING_URI_EXTRACT    content_streaming;
    UMS_DM_CONTENT_TRANSFER_URI_EXTRACT     content_transfer;
	UMS_DM_LIVE_STREAMING_URI_EXTRACT		live_streaming;

}UMS_DM_URI_EXTRACT_UNION;

typedef struct
{
    UMS_DM_CONTAINER_TYPE       container_type;
    UMS_DM_PVR_URI_TYPE         uri_type;
    UMS_DM_URI_EXTRACT_UNION    extract;

}UMS_DM_URI_EXTRACT;


/* The ENQ_PREFERRED_STORAGE structure is to be same as one available in
*  si_nq.h, if new members is added in that, then here also need to add the same.
*/
typedef struct
{
    ULONG   language;
    ULONG   default_language;
    ULONG   country;
    ULONG   group;

}ENQ_PREFERRED_STORAGE;

STATUS UMS_DM_MW_GetOSDLanguage(UBYTE *lang);
STATUS UMS_DM_MW_GetDefaultLanguage(UBYTE *lang);
STATUS UMS_DM_MW_GetDeviceMode(UBYTE *device_mode);
STATUS UMS_DM_MW_GetBouquetID(USHORT *bouquet_id);
STATUS UMS_DM_MW_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT dest_buffer_len);
void UMS_DM_MW_IF_SetFeatureEnableState(ULONG feature_id,BOOLEAN enable);

STATUS UMS_DM_Init(void);
STATUS UMS_DM_Term(void);
STATUS UMS_DM_ControlService(UPNP_SERVICES UPnPService, BOOLEAN enable_disable_flag);
STATUS UMS_DM_PLANNER_PLUGIN_HandleCDSResp(UBYTE *response_desc);
STATUS UMS_DM_PLANNER_PLUGIN_HandleCDSUpdate(UMS_CDS_UPDATE update_type, ULONG *val);
STATUS UMS_DM_MW_IF_IsUriValid(UBYTE *uri);
STATUS UMS_DM_MW_IF_ParseUri(UBYTE *uri,
                            UMS_DM_URI_EXTRACT *extract);
STATUS UMS_DM_MW_GetSTBDeliveryMode(UBYTE *delivery_mode);

#endif /* UMS_DM_MW_IF_INCLUDED */
