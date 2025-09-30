/*
	pcmspec.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PCMSPEC_HEADER_H
#define SLIM_PCMSPEC_HEADER_H

#include <slim/basis/base.h>

SLIM_BEGIN_C_LINKAGE


/*
 * TPCMSpec
 *   spec of a PCM sound data
 */
typedef struct TPCMSpec_ TPCMSpec;
struct TPCMSpec_ {
    slim_int  fWholeSize;         /* whole size of src-data */
    slim_int  fSampleRate;        /* sample rate */
    slim_half fChannels;          /* the number of channels (i.e. mono, stereo,...?) */
    slim_half fBitsPerSample;     /* the length of bits per sample of a sample */
    slim_half fSigned;            /* sample-data is signed or not */
    slim_half fEndian;            /* 0:little-endian   1:big-endian */
};

/* TPCMSpec API */
#define TPCMSpec_Set(self,rate,ch,bps,sg,ed,size) {(self)->fSampleRate=(rate);(self)->fChannels=(ch);\
(self)->fBitsPerSample=(bps);(self)->fSigned=(sg);(self)->fEndian=(ed);(self)->fWholeSize=(size);}
#define TPCMSpec_SetSampleRate(self, in_rate) {(self)->fSampleRate = (in_rate); } 
#define TPCMSpec_SetChannel(self, in_channel) {(self)->fChannels = (in_channel); }
#define TPCMSpec_SetBitsPerSample(self, in_bps) {(self)->fBitsPerSample = (in_bps); }
#define TPCMSpec_SetSign(self, in_sign) {(self)->fSigned = (in_sign); }
#define TPCMSpec_SetEndian(self, in_endian) {(self)->fEndian = (in_endian);}
#define TPCMSpec_SetSize(self, in_size) {(self)->fWholeSize = (in_size);}
#define TPCMSpec_Get(self,rate,ch,bps,sg,ed,size) {*(rate)=(self)->fSampleRate;*(ch)=(self)->fChannels;\
*(bps)=(self)->fBitsPerSample;*(sg)=(self)->fSigned;*(ed)=(self)->fEndian;*(size)=(self)->fWholeSize;}
#define TPCMSpec_SampleRate(self) ((self)->fSampleRate)
#define TPCMSpec_Channel(self) ((self)->fChannels)
#define TPCMSpec_BitsPerSample(self) ((self)->fBitsPerSample)
#define TPCMSpec_Signed(self) ((self)->fSigned)
#define TPCMSpec_Endian(self) ((self)->fEndian)
#define TPCMSpec_Size(self) ((self)->fWholeSize)
slim_int TPCMSpec_CalcMag(TPCMSpec *in_src_spec, TPCMSpec *in_dst_spec);

#define SLIM_SOUND_SIZE_UNKNOWN (-1)

#define SLIM_SOUND_CHANNEL_MONORAL    (1)
#define SLIM_SOUND_CHANNEL_STEREO     (2)

#define SLIM_SOUND_BITS_8BIT     (8)
#define SLIM_SOUND_BITS_16BIT   (16)

#define SLIM_SOUND_SIGN_SIGNED   (0)
#define SLIM_SOUND_SIGN_UNSIGNED (1)

#define SLIM_SOUND_ENDIAN_LITTLE (0)
#define SLIM_SOUND_ENDIAN_BIG    (1)

#if 0 /* SoundCtrl should independs ? */

struct TSoundCtrl_ {
    slim_int fVolume;
    slim_int fTempo;
    slim_int fPitch;
};
typedef struct TSoundCtrl_ TSoundCtrl;

#define TSoundCtrl_Set(self,vol,tmp,ptc) {(self)->fVolume=(vol);(self)->fTempo=(tmp);\
(self)->fPitch=(ptc);}
#define TSoundCtrl_SetVolume(self, in_volume) {(self)->fVolume=(vol);}
#define TSoundCtrl_SetTempo(self, in_tempo) {(self)->fTempo = (in_tempo);}
#define TSoundCtrl_SetPitch(self, in_pitch) {(self)->fPitch = (in_pitch);}
#define TSoundCtrl_Get(self,vol,tmp,ptc) {*(vol)=(self)->fVolume;*(tmp)=(self)->fTempo;\
*(ptc)=(self)->fPitch;}
#define TSoundCtrl_Volume(self) ((self)->fVolume)
#define TSoundCtrl_Tempo(self) ((self)->fTempo)
#define TSoundCtrl_Pitch(self) ((self)->fPitch)

#define SLIM_SOUND_VOLUME_MIN (0)
#define SLIM_SOUND_VOLUME_MAX (100)
#define SLIM_SOUND_TEMPO_MIN (0)
#define SLIM_SOUND_TEMPO_NORMAL (0)
#define SLIM_SOUND_TEMPO_MAX (255)
#define SLIM_SOUND_PITCH_FLAT (-6)
#define SLIM_SOUND_PITCH_NORMAL (0)
#define SLIM_SOUND_PITCH_SHARP (6)

#endif

SLIM_END_C_LINKAGE

#endif /* SLIM_PCMSpec_HEADER_H */
