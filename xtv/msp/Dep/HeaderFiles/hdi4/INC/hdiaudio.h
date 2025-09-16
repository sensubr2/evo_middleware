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
*  File Name           : hdiaudio.h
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
*  $Revision:   1.11  $$Author:   jhoonshin  $$Date:   Jan 12 2009 18:46:46  $
*
******************************************************************************/

#ifndef _HDIAUDIO_H
#define _HDIAUDIO_H

#define AUDIO_TYPE_NOT_SUPPORTED 16

typedef enum audio_state
{
    AUDIO_RUNNING   = 0,
    AUDIO_STOPPED   = 1,
    AUDIO_ERROR     = 2,
    AUDIO_DESCRAMBLE_FAILED=3
} AUDIO_STATE;

/* defined in type.h  as these parameters are used by Application
typedef enum audio_coding_standards
typedef enum mpeg_a_spl_freqs
typedef enum mpeg_a_modes
typedef enum mpeg_a_emphasis
typedef struct mpeg_audio_parameters
typedef struct ac3_audio_parameters
*/

typedef enum ac3_dyn_range
{
    AC3_NO_COMPRESSION = 0,
    LINE_MODE = 1,
    RF_MODE = 2
} AC3_DYN_RANGE;

typedef enum dolby_op_mode
{
    ENHANCE_LINE_MONO = 0,
    ENHANCE_LINE_STEREO = 1,
    ENHANCE_RF = 2
} DOLBY_OP_MODE;

typedef struct audio_status
{
    AUDIO_STATE      state;
    AUDIO_CODING_STANDARDS standard_id;
    union
    {
        MPEG_AUDIO_PARAMETERS mpeg_status;
        AC3_AUDIO_PARAMETERS  ac3_status;
    } parameters;
} AUDIO_STATUS;

/* defined in type.h  as these parameters are used by Application
typedef enum audio_routing
*/
typedef enum audio_type
{
    MPEG1_PES = 0,
    MPEG2_PES = 1,
    LPCM_PES = 2,
    PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF  = 3
} AUDIO_TYPE;

extern HDI_STATUS CORESetAudioLimits (BYTE    min_level,
                                      BYTE    max_level,
                                      BOOLEAN balance);
extern HDI_STATUS CORESetIEC958AudioDelayLimit (USHORT max_delay);
extern HDI_STATUS CORESetDigitalAudioDelayLimit (DIGITAL_AUDIO_OUTPUT output,
                                                 USHORT max_delay);
extern HDI_STATUS CORESetDigitalAudioLimits (DIGITAL_AUDIO_OUTPUT output,
                                             BYTE min_level,
                                             BYTE max_level);

extern HDI_STATUS HDIStartAudioXt (DEVICE_NO decoder);
extern HDI_STATUS HDIStopAudioXt (DEVICE_NO decoder);
extern HDI_STATUS HDISetAC3Downmixing (AC3_DOWNMIX_METHODS downmixing);
extern HDI_STATUS HDIGetAudioStatusXt (DEVICE_NO decoder,
                                       AUDIO_STATUS *a_status_p);
extern HDI_STATUS HDISetAudioRouting (AUDIO_ROUTING routing_mode);
extern HDI_STATUS HDISetAudioLevels (BYTE left_level,
                                     BYTE right_level);
extern HDI_STATUS HDISetAudioMute (BOOLEAN mute);
extern HDI_STATUS HDISetIEC958AudioSourceXt (DEVICE_NO decoder,
                                             DIGITAL_AUDIO_SOURCES source);
extern HDI_STATUS HDISetDigitalAudioSourceXt (DEVICE_NO decoder,
                                              DIGITAL_AUDIO_OUTPUT output,
                                              DIGITAL_AUDIO_SOURCES source );
extern HDI_STATUS HDISetAC3DynamicRangeMode (AC3_DYN_RANGE mode);
extern HDI_STATUS HDISetDolbyDigitalOpMode (DOLBY_OP_MODE mode);
extern HDI_STATUS HDIPlaySoundFileXt (DEVICE_NO decoder,
                                      AUDIO_TYPE audio_type,
                                      UBYTE *audio_sample,
                                      ULONG number_of_bytes,
                                      ULONG event_qualifier);
extern HDI_STATUS HDIPlaySoundFileInLoop (DEVICE_NO decoder,
                                          AUDIO_TYPE audio_type,
                                          UBYTE *audio_sample,
                                          ULONG number_of_bytes,
                                          ULONG event_qualifier,
                                          ULONG loop_count);
extern HDI_STATUS HDIStopSoundFileXt (DEVICE_NO decoder);
extern HDI_STATUS HDISetIEC958AudioDelay (USHORT delay);
extern HDI_STATUS HDISetDigitalAudioDelay (DIGITAL_AUDIO_OUTPUT output,
                                           USHORT delay );
extern HDI_STATUS HDIStartIEC958AC3AudioXt (DEVICE_NO decoder);
extern HDI_STATUS HDIStopIEC958AC3AudioXt (DEVICE_NO decoder);
extern HDI_STATUS HDIStartDigitalAudioXt (DEVICE_NO decoder,
                                          DIGITAL_AUDIO_OUTPUT output );
extern HDI_STATUS HDIStopDigitalAudioXt (DEVICE_NO decoder ,
                                         DIGITAL_AUDIO_OUTPUT output);

extern HDI_STATUS HDISetDigitalAudioMute (BOOLEAN mute);
extern HDI_STATUS HDISetDigitalAudioLevel (DIGITAL_AUDIO_OUTPUT output, BYTE volume_level);

#endif /* #ifndef _HDIAUDIO_H */
