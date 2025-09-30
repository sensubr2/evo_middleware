/*
	miglue.h
	Copyright(c) 2010-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_MIGLUE_H
#define SLIM_MIGLUE_H

#include "mitypes.h"

SLIM_BEGIN_C_LINKAGE

typedef struct MIFuncs_ MIFuncs;
typedef struct MISrcInfo_ MISrcInfo;

typedef enum {
	MI_EVENT_LOADSTART = 0,
	MI_EVENT_PROGRESS,
	MI_EVENT_SUSPEND,
	MI_EVENT_ABORT,
	MI_EVENT_ERROR,
	MI_EVENT_EMPTIED,
	MI_EVENT_STALLED,
	MI_EVENT_PLAY,
	MI_EVENT_PAUSE,
	MI_EVENT_LOADEDMETADATA,
	MI_EVENT_LOADEDDATA,
	MI_EVENT_WAITING,
	MI_EVENT_PLAYING,
	MI_EVENT_CANPLAY,
	MI_EVENT_CANPLAYTHROUGH,
	MI_EVENT_SEEKING,
	MI_EVENT_SEEKED,
	MI_EVENT_TIMEUPDATE,
	MI_EVENT_ENDED,
	MI_EVENT_RATECHANGE,
	MI_EVENT_DURATIONCHANGE,
	MI_EVENT_VOLUMECHANGE,
	MI_EVENT_Enums
} MI_EVENT;

typedef enum {
	MI_E_OK = 0,
	MI_E_NOMEM = -1,
	MI_E_INVALID_STATE = -2,
	MI_E_INVALID_VALUE = -3,
	MI_E_Enums = -4
} MI_E;

typedef enum {
	MI_MEDIA_ERR_NO_ERROR,
	MI_MEDIA_ERR_ABORTED,
	MI_MEDIA_ERR_NETWORK,
	MI_MEDIA_ERR_DECODE,
	MI_MEDIA_ERR_SRC_NOT_SUPPORTED,
	MI_MEDIA_ERR_Enums
} MI_MEDIA_ERR;

typedef enum {
	MI_NETWORK_STATE_EMPTY,
	MI_NETWORK_STATE_IDLE,
	MI_NETWORK_STATE_LOADING,
	MI_NETWORK_STATE_NO_SOURCE,
	MI_NETWORK_STATE_Enums
} MI_NETWORK_STATE;

typedef enum {
	MI_READY_STATE_HAVE_NOTHING,
	MI_READY_STATE_HAVE_METADATA,
	MI_READY_STATE_HAVE_CURRENT_DATA,
	MI_READY_STATE_HAVE_FUTURE_DATA,
	MI_READY_STATE_HAVE_ENOUGH_DATA,
	MI_READY_STATE_Enums
} MI_READY_STATE;

typedef enum {
	MI_CANPLAY_NOT_SUPPORTED,
	MI_CANPLAY_MAYBE,
	MI_CANPLAY_PROBABLY,
	MI_CANPLAY_Enums
} MI_CANPLAY;

typedef enum {
	MI_PRELOAD_NONE,
	MI_PRELOAD_METADATA,
	MI_PRELOAD_AUTO,
	MI_PRELOAD_UNDEFINED,
	MI_PRELOAD_Enums
} MI_PRELOAD;

typedef MI_MEDIA_ERR (*MI_GetErrorProc)(void *instance);
typedef MI_NETWORK_STATE (*MI_GetNetworkStatusProc)(void *instance);
typedef MI_PRELOAD (*MI_GetPreloadProc)(void *instance);
typedef MI_E (*MI_SetPreloadProc)(void *instance, MI_PRELOAD in_value);
typedef mi_bool (*MI_GetFirstBufferedProc)(void *instance, mi_float *out_start, mi_float *out_end);
typedef mi_bool (*MI_GetNextBufferedProc)(void *instance, mi_float *out_start, mi_float *out_end);
typedef MI_E (*MI_LoadProc)(void *instance);
typedef MI_CANPLAY(*MI_CanPlayTypeProc)(void *instance, mi_char *in_type, mi_int in_type_len);
typedef MI_READY_STATE (*MI_GetReadyStateProc)(void *instance);
typedef mi_bool (*MI_GetSeekingProc)(void *instance);
typedef mi_float (*MI_GetCurrentTimeProc)(void *instance);
typedef MI_E (*MI_SetCurrentTimeProc)(void *instance, mi_float in_value);
typedef mi_float (*MI_GetStartTimeProc)(void *instance);
typedef MI_E (*MI_GetDurationProc)(void *instance, mi_float *out_value);
typedef mi_bool (*MI_GetPausedProc)(void *instance);
typedef mi_float (*MI_GetDefaultPlaybackRateProc)(void *instance);
typedef MI_E (*MI_SetDefaultPlaybackRateProc)(void *instance, mi_float in_value);
typedef mi_float (*MI_GetPlaybackRateProc)(void *instance);
typedef MI_E (*MI_SetPlaybackRateProc)(void *instance, mi_float in_value);
typedef mi_bool (*MI_GetFirstPlayedProc)(void *instance, mi_float *out_start, mi_float *out_end);
typedef mi_bool (*MI_GetNextPlayedProc)(void *instance, mi_float *out_start, mi_float *out_end);
typedef mi_bool (*MI_GetFirstSeekableProc)(void *instance, mi_float *out_start, mi_float *out_end);
typedef mi_bool (*MI_GetNextSeekableProc)(void *instance, mi_float *out_start, mi_float *out_end);
typedef mi_bool (*MI_GetEndedProc)(void *instance);
typedef mi_bool (*MI_GetAutoplayProc)(void *instance);
typedef MI_E (*MI_SetAutoplayProc)(void *instance, mi_bool in_value);
typedef mi_bool (*MI_GetLoopProc)(void *instance);
typedef MI_E (*MI_SetLoopProc)(void *instance, mi_bool in_value);
typedef MI_E (*MI_PlayProc)(void *instance);
typedef MI_E (*MI_PauseProc)(void *instance);
typedef mi_bool (*MI_GetControlsProc)(void *instance);
typedef MI_E (*MI_SetControlsProc)(void *instance, mi_bool in_value);
typedef mi_float (*MI_GetVolumeProc)(void *instance);
typedef MI_E (*MI_SetVolumeProc)(void *instance, mi_float in_value);
typedef mi_bool (*MI_GetMutedProc)(void *instance);
typedef MI_E (*MI_SetMutedProc)(void *instance, mi_bool in_value);
typedef mi_bool (*MI_GetNextEventProc)(void *instance, MI_EVENT *out_event, void **out_param);
typedef mi_bool (*MI_GetIntrinsicSizeProc)(void *instance, mi_int *out_width, mi_int *out_height);
typedef MI_E (*MI_SetSrcProc)(void *instance, mi_char *in_src, mi_int in_src_len, mi_char *in_header, mi_int in_header_len);
typedef void* (*MI_GetCurrentSrcProc)(void *instance);
typedef MI_E (*MI_SetPosterProc)(void *instance, mi_char *in_poster, mi_int in_poster_len, mi_char *in_header, mi_int in_header_len);
typedef void (*MI_NotifyPluginThreadProc)(void *instance);
typedef MISrcInfo* (*MI_CreateSrcInfoProc)(void *instance, void *in_handle, mi_char *in_src, mi_int in_src_len, mi_char *in_header, mi_int in_header_len, mi_char *in_type, mi_int in_type_len, mi_bool in_is_media_matched);
typedef void (*MI_DeleteSrcInfoProc)(void *instance, MISrcInfo *in_srcinfo);
typedef MI_E (*MI_NotifyCandidateProc)(void *instance);

struct MIFuncs_ {
	MI_GetErrorProc fGetErrorProc;
	MI_GetNetworkStatusProc fGetNetworkStatusProc;
	MI_GetPreloadProc fGetPreloadProc;
	MI_SetPreloadProc fSetPreloadProc;
	MI_GetFirstBufferedProc fGetFirstBufferedProc;
	MI_GetNextBufferedProc fGetNextBufferedProc;
	MI_LoadProc fLoadProc;
	MI_CanPlayTypeProc fCanPlayTypeProc;
	MI_GetReadyStateProc fGetReadyStateProc;
	MI_GetSeekingProc fGetSeekingProc;
	MI_GetCurrentTimeProc fGetCurrentTimeProc;
	MI_SetCurrentTimeProc fSetCurrentTimeProc;
	MI_GetStartTimeProc fGetStartTimeProc;
	MI_GetDurationProc fGetDurationProc;
	MI_GetPausedProc fGetPausedProc;
	MI_GetDefaultPlaybackRateProc fGetDefaultPlaybackRateProc;
	MI_SetDefaultPlaybackRateProc fSetDefaultPlaybackRateProc;
	MI_GetPlaybackRateProc fGetPlaybackRateProc;
	MI_SetPlaybackRateProc fSetPlaybackRateProc;
	MI_GetFirstPlayedProc fGetFirstPlayedProc;
	MI_GetNextPlayedProc fGetNextPlayedProc;
	MI_GetFirstSeekableProc fGetFirstSeekableProc;
	MI_GetNextSeekableProc fGetNextSeekableProc;
	MI_GetEndedProc fGetEndedProc;
	MI_GetAutoplayProc fGetAutoplayProc;
	MI_SetAutoplayProc fSetAutoplayProc;
	MI_GetLoopProc fGetLoopProc;
	MI_SetLoopProc fSetLoopProc;
	MI_PlayProc fPlayProc;
	MI_PauseProc fPauseProc;
	MI_GetControlsProc fGetControlsProc;
	MI_SetControlsProc fSetControlsProc;
	MI_GetVolumeProc fGetVolumeProc;
	MI_SetVolumeProc fSetVolumeProc;
	MI_GetMutedProc fGetMutedProc;
	MI_SetMutedProc fSetMutedProc;
	MI_GetNextEventProc fGetNextEventProc;
	MI_GetIntrinsicSizeProc fGetIntrinsicSizeProc;
	MI_SetSrcProc fSetSrcProc;
	MI_GetCurrentSrcProc fGetCurrentSrcProc;
	MI_SetPosterProc fSetPosterProc;
	MI_NotifyPluginThreadProc fNotifyPluginThreadProc;
	MI_CreateSrcInfoProc fCreateSrcInfoProc;
	MI_DeleteSrcInfoProc fDeleteSrcInfoProc;
	MI_NotifyCandidateProc fNotifyCandidateProc;
};

typedef MI_E (*MB_GetNextChildSourceProc)(void *instance, MISrcInfo **out_srcinfo);
typedef void (*MB_ResetChildPointerProc)(void *instance);
struct MBFuncs_ {
	MB_GetNextChildSourceProc fGetNextChildSourceProc;
	MB_ResetChildPointerProc fResetChildPointerProc;
};
typedef struct MBFuncs_ MBFuncs;

SLIM_END_C_LINKAGE

#endif /* SLIM_MIGLUE_H */
