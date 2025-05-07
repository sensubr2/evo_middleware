/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  transcoder.h
*  Author              :  Karthickr
*  Originated          :  03/06/2013
*
*  Description         : This is the interface to the transcoder consumer
*						of the xconn module.
*
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef TRANSCODER_H_INCLUDED
#define TRANSCODER_H_INCLUDED

/* Transcoder profile properties */
typedef enum _transcoder_profile_prop
{
    /* 0xE8000000 */ TRANSCODER_PROFILE_PROP_PROFILE_NAME            = 0xE8000000,
    /* 0xE8000001 */ TRANSCODER_PROFILE_PROP_PROFILE_ID,
    /* 0xE8000002 */ TRANSCODER_PROFILE_PROP_MUXER_CONTAINER_TYPE,
    /* 0xE8000003 */ TRANSCODER_PROFILE_PROP_VIDEO_ENCODING_FORMAT,
    /* 0xE8000004 */ TRANSCODER_PROFILE_PROP_VIDEO_ENCODING_RESOLUTION,
    /* 0xE8000005 */ TRANSCODER_PROFILE_PROP_AUDIO_ENCODING_FORMAT,
    /* 0xE8000006 */ TRANSCODER_PROFILE_PROP_AUDIO_ENCODING_SAMPLE_RATE,
    /* 0xE8000007 */ TRANSCODER_PROFILE_PROP_OUTPUT_BIT_RATE,
    /* 0xE8000008 */ TRANSCODER_PROFILE_PROP_OUTPUT_BIT_RATE_CONTROL,
    /* 0xE8000009 */ TRANSCODER_PROFILE_PROP_DLNA_ORG_PN,
    /* 0xE800000A */ TRANSCODER_PROFILE_PROP_ASPECT_RATIO,
    /* 0xE800000B */ TRANSCODER_PROFILE_PROP_VIDEO_FRAME_RATE
}TRANSCODER_PROFILE_PROP;

typedef struct _transcoder_profile_dimension
{
    ULONG    height;
    ULONG    width;
}TRANSCODER_PROFILIE_DIMENSION;

typedef struct _transcoder_profile_string
{
    UBYTE    *str;
    USHORT    str_len;
}TRANSCODER_PROFILE_STRING;

typedef union
{
    ULONG    val_int;
    TRANSCODER_PROFILIE_DIMENSION    val_dim;
    TRANSCODER_PROFILE_STRING        val_str;
}TRANSCODER_PROFILE_PROP_VALUE;

extern DEVICE_NO xc_num_transcoders;

typedef STATUS (*TRANSCODER_PROFILEPROBPRINTER)(ULONG profile_indx, char *dest, int *length);

STATUS TRANSCODER_SetTranscoderParams(DEVICE_NO trancoder, ULONG profile_id);
STATUS TRANSCODER_GeneratePSI(DEVICE_NO trancoder, ULONG profile_id);
STATUS TRANSCODER_Init(void);
ULONG TRANSCODER_GetOutputBitRate(ULONG profile_id);
STATUS TranscoderGetPSI(DEVICE_NO trancoder, SHIM_MS_PAT_AND_PMT *pat_pmt);
STATUS TRANSCODER_GetTranscoderProfilesProp(USHORT profile_num, TRANSCODER_PROFILE_PROP prop, TRANSCODER_PROFILE_PROP_VALUE *prop_value);
STATUS TRANSCODER_GetNumberOfTranscoderProfiles(USHORT *num_profiles);

STATUS TRANSCODER_PrintAudioEncodingFormat(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintVideoEncodingFormat(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintVideoEncodingProfile(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintVideoEncodingProfileLevel(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintAudioEncodingProfile(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintAudioEncodingProfileLevel(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintVideoEncodingResolution(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintVideoEncodingFrameRate(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintVideoEncodingAspectRatio(ULONG profile_indx, char *dest, int *length);
STATUS TRANSCODER_PrintMuxerBitRate(ULONG profile_indx, char *dest, int *length);

#endif /* !TRANSCODER_H_INCLUDED*/

