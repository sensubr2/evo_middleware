/*
	mp_peer.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef MP_PEER_H
#define MP_PEER_H
#include <slim/slim.h>
#include "mp_string.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*!
	\addtogroup mediaplayer
	@{
*/
/*! Playstates for the video/audio object as defined */
typedef enum{
	MP_PLAYSTATE_STOPPED = 0,
	MP_PLAYSTATE_PLAYING = 1,
	MP_PLAYSTATE_PAUSED = 2,
	MP_PLAYSTATE_CONNECTING = 3,
	MP_PLAYSTATE_BUFFERING = 4,	
	MP_PLAYSTATE_FINISHED = 5,		
	MP_PLAYSTATE_ERROR = 6
} MPPlayState;


/************************************************************************/
/*                                                                      */
/************************************************************************/

/*#####################*/
/*# CONSTRUCT SECTION #*/
/*#####################*/

typedef enum {
		MP_E_OK = 0,
		MP_E_NOMEM = -1,
		MP_E_INVALID_STATE = -2,
		MP_E_INVALID_VALUE = -3,
		MP_E_Enums = -4	/* What does it mean? */
} MP_E;

/*!
 *	\brief <h2>Codes for MediaError.</h2>
 *	\enum MP_MEDIA_ERR
 *
 *	MEDIA_ERR_NO_ERROR - no error
 *	MEDIA_ERR_ABORTED - the fetching process was aborted
 *	MEDIA_ERR_NETWORK - a network error
 *	MEDIA_ERR_DECODE - an error while decoding
 *	MEDIA_ERR_SRC_NOT_SUPPORTED - the src attribute was not suitable
 *	READY_STATE_Enums - reserved for enum's amount
 */
typedef enum {
		MEDIA_ERR_NO_ERROR,
		MEDIA_ERR_ABORTED,
		MEDIA_ERR_NETWORK,
		MEDIA_ERR_DECODE,
		MEDIA_ERR_SRC_NOT_SUPPORTED,
		MEDIA_ERR_Enums
} MP_MEDIA_ERR;

/*!
 *	\brief <h2>Codes for current network states.</h2>
 *	\enum MP_NETWORK_STATE
 *
 *	NETWORK_STATE_EMPTY - the media element is not initialized
 *	NETWORK_STATE_IDLE - the media element is initialized, but it is not actually using the network
 *	NETWORK_STATE_LOADING - the data is being loaded
 *	NETWORK_STATE_NO_SOURCE - resource is not found
 *	READY_STATE_Enums - reserved for enum's amount
 */
typedef enum {
		NETWORK_STATE_EMPTY,
		NETWORK_STATE_IDLE,
		NETWORK_STATE_LOADING,
		NETWORK_STATE_NO_SOURCE,
		NETWORK_STATE_Enums
} MP_NETWORK_STATE;

/*!
 *	\brief <h2>Codes for current preload states.</h2>
 *	\enum MP_PRELOAD
 *
 *	MP_PRELOAD_NONE - when prelad attribute has keyword "none"
 *	MP_PRELOAD_METADATA - when prelad attribute has keyword "metadata"
 *	MP_PRELOAD_AUTO - when prelad attribute has keyword "auto" or empty string
 *	READY_STATE_Enums - reserved for enum's amount
 */
typedef enum {
		MP_PRELOAD_NONE,
		MP_PRELOAD_METADATA,
		MP_PRELOAD_AUTO, /* DEFAULT */
		MP_PRELOAD_Enums
} MP_PRELOAD;

/*!
 *	\brief <h2>Codes for result canPlayType function.</h2>
 *	\enum MP_CANPLAY
 *
 *	MP_CANPLAY_NOT_SUPPORTED - when return empty string
 *	MP_CANPLAY_MAYBE - when return "maybe"
 *	MP_CANPLAY_PROBABLY - when return "probably"
 *	READY_STATE_Enums - reserved for enum's amount
 */
typedef enum {
		MP_CANPLAY_NOT_SUPPORTED,
		MP_CANPLAY_MAYBE,
		MP_CANPLAY_PROBABLY,
		MP_CANPLAY_Enums
} MP_CANPLAY;

/*!
 *	\brief <h2>Codes for media element states.</h2>
 *	\enum MP_READY_STATE
 *
 *	READY_STATE_HAVE_NOTHING - no data and information about media resource is available
 *	READY_STATE_HAVE_METADATA - duration of the resource is available
 *	READY_STATE_HAVE_CURRENT_DATA - data for current playback position (e.g. in video only data from the current frame is available, not from the next one)
 *	READY_STATE_HAVE_FUTURE_DATA - data for current frame and at least the next frame
 *	READY_STATE_HAVE_ENOUGH_DATA - extends READY_STATE_HAVE_FUTURE_DATA of an assurance, that there is more data already fetched and current playback position only overtake the available data at the playback's ending
 *	READY_STATE_Enums - reserved for enum's amount
 */
typedef enum {
		READY_STATE_HAVE_NOTHING,
		READY_STATE_HAVE_METADATA,
		READY_STATE_HAVE_CURRENT_DATA,
		READY_STATE_HAVE_FUTURE_DATA,
		READY_STATE_HAVE_ENOUGH_DATA,
		READY_STATE_Enums
} MP_READY_STATE;

/*################*/
/*# BASE SECTION #*/
/*################*/

SLIM_API
slim_bool MP_CreateInstancePeer(TBrowserWindow* in_bw, TOIPFInstanceID* inout_id);

SLIM_API
slim_bool MP_RemoveInstancePeer(TBrowserWindow* in_bw, TOIPFInstanceID* in_id);

/*##...##########*/
/*# ... SECTION #*/
/*##...##########*/

/*!
 *	\brief <h2>Updates the screen rectangle of the Media Player object for display in windowed mode. It is called when the width and height properties of the video broadcast object are changed.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_x new X coordinate of the video playback window, in platform coordinates
 *	\param in_y new Y coordinate of the video playback window, in platform coordinates
 *	\param in_width new width of the video playback window
 *	\param in_height new height of the video playback window
 *
 *	\return Media player error code
 */
SLIM_API
MP_E MP_UpdateScreenRectanglePeer(TOIPFInstanceID* inout_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height);

/*!
 *	\brief <h2>Retrieves the current fullscreen status of the Media Player object</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval fullscreen state information (slim_true for fullscreen, slim_false for windowed)
 *
 *	\return Media player error code
 */
SLIM_API
MP_E MP_GetFullScreenPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/*!
 *	\brief <h2>Tells the platform to switch the display of the specified Media Player object to full screen.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val slim_true for fullscreen, slim_false for windowed
 *
 *	\return Media player error code
 */
SLIM_API
MP_E MP_SetFullScreenPeer(TOIPFInstanceID* inout_instance, slim_bool in_val);

/*###############*/
/*# IDL SECTION #*/
/*###############*/

/***************/
/* error state */
/***************/

/*!
 *	\brief <h2>Gets current code for the error.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Error code received, see: ::MP_MEDIA_ERR
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetErrorCodePeer(TOIPFInstanceID* inout_instance, MP_MEDIA_ERR *out_retval); /* slim_half */

/*****************/
/* network state */
/*****************/

/*!
 *	\brief <h2>Gets src attribute - the address of an video file (valid non-empty URL).</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval URL received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetSrcPeer(TOIPFInstanceID* inout_instance, MPString *out_retval);

/*!
 *	\brief <h2>Sets src attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of src attribute
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetSrcPeer(TOIPFInstanceID* inout_instance, slim_char* in_val);

/*!
 *	\brief <h2>Gets currentSrc attribute - the address of an video file (valid URL) initially empty string.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval URL received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetCurrentSrcPeer(TOIPFInstanceID* inout_instance, MPString *out_retval);


/*!
 *	\brief <h2>Gets networkState - current network activity.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval networkState received, see: ::MP_NETWORK_STATE
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetNetworkStatePeer(TOIPFInstanceID* inout_instance, MP_NETWORK_STATE *out_retval); /* slim_half */

/*!
 *	\brief <h2>Gets preload attribute ("none" | "metadata" | "auto").</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Preload attribute received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetPreloadPeer(TOIPFInstanceID* inout_instance, MPString *out_retval); /* Enum String */

/*!
 *	\brief <h2>Sets preload attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of preload attribute
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetPreloadPeer(TOIPFInstanceID* inout_instance, slim_char* in_val); /* Enum String */

/*!
 *	\brief <h2>Gets number of ranges represented by the TimeRanges object</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Number of ranges represented by the object
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetBufferedLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval);

/*!
 *	\brief <h2>Gives information about start point and end point of the given range - specified by index in second parameter.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_index Range's index
 *	\param out_start Start point received
 *	\param out_end End point received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_BufferedRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index, slim_double *out_start, slim_double *out_end);

/*!
 *	\brief <h2>Resets media element and loads new resource.</h2>
 *
 *	\param inout_instance Media Player instance
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_LoadPeer(TOIPFInstanceID* inout_instance);

/*!
 *	\brief <h2>Gives proper response depending on type of media resources, specified in second parameter. Response could be one of the following (empty | "propably" | "maybe").</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_type Type of media resources
 *	\param out_retval Response received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_CanPlayTypePeer(TOIPFInstanceID* inout_instance, slim_char* in_type, MPString *out_retval); /* Enum String */

/***************/
/* ready state */
/***************/

/*!
 *	\brief <h2>Gets current state of media element.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval State received, see: ::MP_READY_STATE
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetReadyStatePeer(TOIPFInstanceID* inout_instance, MP_READY_STATE *out_retval); /* slim_half */

/*!
 *	\brief <h2>Gets seeking attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Seek state information
 *
 *	\return Media player error code
 */
SLIM_API
MP_E MP_IsSeekingPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/******************/
/* playback state */
/******************/

/*!
 *	\brief <h2>Gets current playback position.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Current playback time in seconds received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetCurrentTimePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval);

/*!
 *	\brief <h2>Sets current playback position.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of current playback time in seconds
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetCurrentTimePeer(TOIPFInstanceID* inout_instance, slim_double in_val);

/*!
 *	\brief <h2>Gets the start time of playback.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Time in seconds received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetInitialTimePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval);

/*!
 *	\brief <h2>Gets the time of the end of the media resource.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Time in seconds received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetDurationPeer(TOIPFInstanceID* inout_instance, slim_double *out_retval);

/* + startOffsetTime + */

/*!
 *	\brief <h2>Provide information if media controller object is paused media controller.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Pause state information
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_IsPausedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/*!
 *	\brief <h2>Gets the desired playback speed of media resource.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Speed received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetDefaultPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval);

/*!
 *	\brief <h2>Sets the desired playback speed of media resource.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of speed
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetDefaultPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double in_val);

/*!
 *	\brief <h2>Gets the effective playback rate - actual playback speed of media resource.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Speed received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval);

/*!
 *	\brief <h2>Sets the effective playback rate - actual playback speed of media resource.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of speed
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double in_val);

/*!
 *	\brief <h2>Gets number of ranges represented by the TimeRanges object</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Number of ranges represented by the object
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetPlayedLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval);

/*!
 *	\brief <h2>Gives information about start point and end point of the given range - specified by index in second parameter.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_index Range's index
 *	\param out_start Start point received
 *	\param out_end End point received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_PlayedRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index, slim_double *out_start, slim_double *out_end);

/*!
 *	\brief <h2>Gets number of ranges represented by the TimeRanges object</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Number of ranges represented by the object
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetSeekableLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval);

/*!
 *	\brief <h2>Gives information about start point and end point of the given range - specified by index in second parameter.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_index Range's index
 *	\param out_start Start point received
 *	\param out_end End point received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SeekableRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index, slim_double *out_start, slim_double *out_end);

/*!
 *	\brief <h2>Provide information if playback is ended and the direction of playback is forward.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Ended playback state information
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_IsEndedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/*!
 *	\brief <h2>Provide information if autoplay attribute is set.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Autoplay state information
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_IsAutoplayPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/*!
 *	\brief <h2>Sets autoplay attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of autoplay attribute
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetAutoplayPeer(TOIPFInstanceID* inout_instance, slim_bool in_val);

/*!
 *	\brief <h2>Provide information if loop attribute is set.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Loop state information
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_IsLoopPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/*!
 *	\brief <h2>Sets loop attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of loop attribute
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetLoopPeer(TOIPFInstanceID* inout_instance, slim_bool in_val);

/*!
 *	\brief <h2>Play the media element.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_rate New value of speed (0 - current speed)
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_PlayPeer(TOIPFInstanceID* inout_instance, slim_double in_rate);

/*!
 *	\brief <h2>Pause the media element.</h2>
 *
 *	\param inout_instance Media Player instance
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_PausePeer(TOIPFInstanceID* inout_instance);

/*******************/
/* media controler */
/*******************/

/* + mediaGroup + */

/* + controller + */

/************/
/* controls */
/************/

/*!
 *	\brief <h2>Provide information if controls attribute is set.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Controls state information
 *
 *	\return Media player error code
 */	
SLIM_API 
MP_E MP_IsControlsPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/*!
 *	\brief <h2>Sets controls attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of Controls attribute
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetControlsPeer(TOIPFInstanceID* inout_instance, slim_bool in_val);

/*!
 *	\brief <h2>Gets playback volume in the range 0.0 to 1.0 - respectively silent to loudest.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Volume received
 *
 *	\return Media player error code
 */	
SLIM_API 
MP_E MP_GetVolumePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval);

/*!
 *	\brief <h2>Sets playback volume.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of volume
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetVolumePeer(TOIPFInstanceID* inout_instance, slim_double in_val);

/*!
 *	\brief <h2>Provide information if muted attribute is set - if audio channels are muted</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Muted state information
 *
 *	\return Media player error code
 */	
SLIM_API 
MP_E MP_IsMutedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval);

/*!
 *	\brief <h2>Sets muted attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of muted attribute
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetMutedPeer(TOIPFInstanceID* inout_instance, slim_bool in_val);

/* + defaultMuted + */

/**********/
/* tracks */
/**********/

/* + audioTracks + */

/* + videoTracks + */

/* + textTracks + */

/* + addTextTrack() + */

/******************************/
/* interface HTMLVideoElement */
/******************************/

/*UNPEERED::width*/

/*UNPEERED::height*/

/*!
 *	\brief <h2>Gets the width of the video elements's playback area.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Width received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetVideoWidthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval);

/*!
 *	\brief <h2>Gets the height of the video elements's playback area.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval Height received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetVideoHeightPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval);

/*!
 *	\brief <h2>Gets the poster attribute - the address of an image file (valid non-empty URL).</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param out_retval URL received
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_GetPosterPeer(TOIPFInstanceID* inout_instance, MPString *out_retval);

/*!
 *	\brief <h2>Sets poster attribute.</h2>
 *
 *	\param inout_instance Media Player instance
 *	\param in_val New value of poster attribute
 *
 *	\return Media player error code
 */
SLIM_API 
MP_E MP_SetPosterPeer(TOIPFInstanceID* inout_instance, slim_char* in_val);

/*###################*/
/*# OTHER'S SECTION #*/
/*###################*/

/* FOR FUTURE USE: */
SLIM_API
slim_int MP_StopPeer(TOIPFInstanceID* inout_instance);
SLIM_API
slim_int MP_SeekPeer(TOIPFInstanceID* inout_instance, slim_int in_pos);
SLIM_API
slim_int MP_GetPlayStatePeer(TOIPFInstanceID* inout_instance);
SLIM_API
slim_int MP_GetTrackPropertiesPeer(TOIPFInstanceID* inout_instance, slim_int *out_curtrack, slim_int *out_totaltracks);
SLIM_API
slim_int MP_ChangeTrackPeer(TOIPFInstanceID* inout_instance, slim_int in_track);
SLIM_API
void MP_SetPersistAfterDiscardInstancePeer(TOIPFInstanceID* inout_instance, slim_bool in_persist);

/*###################*/
/*# MEDIA EVENTS #*/
/*###################*/

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the media actually has started playing
 */
slim_int
Html5_MediaEvent_Generate_onplaying(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *	\note Script to be run when the media is paused either by the user or programmatically
 */
slim_int
Html5_MediaEvent_Generate_onpause(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *	\note Script to be run when the media has reach the end (a useful event for messages like "thanks for listening")
 */
slim_int
Html5_MediaEvent_Generate_onended(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note  Script to be run when an error occurs when the file is being loaded 
 */
slim_int
Html5_MediaEvent_Generate_onerror(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run on abort
 */
slim_int
Html5_MediaEvent_Generate_onabort(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when a file is ready to start playing (when it has buffered enough to begin)
 */
slim_int
Html5_MediaEvent_Generate_oncanplay(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when a file can be played all the way to the end without pausing for buffering
 */
slim_int
Html5_MediaEvent_Generate_oncanplaythrough(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the length of the media changes
 */
slim_int
Html5_MediaEvent_Generate_ondurationchange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when something bad happens and the file is suddenly unavailable (like unexpectedly disconnects)
 */
slim_int
Html5_MediaEvent_Generate_onemptied(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when media data is loaded
 */
slim_int
Html5_MediaEvent_Generate_onloadeddata(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when meta data (like dimensions and duration) are loaded 
 */
slim_int
Html5_MediaEvent_Generate_onloadedmetadata(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run just as the file begins to load before anything is actually loaded
 */
slim_int
Html5_MediaEvent_Generate_onloadstart(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the media is ready to start playing
 */
slim_int
Html5_MediaEvent_Generate_onplay(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the browser is in the process of getting the media data
 */
slim_int
Html5_MediaEvent_Generate_onprogress(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run each time the playback rate changes (like when a user switches to a slow motion or fast forward mode)
 */
slim_int
Html5_MediaEvent_Generate_onratechange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the seeking attribute is set to false indicating that seeking has ended
 */
slim_int
Html5_MediaEvent_Generate_onseeked(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the seeking attribute is set to true indicating that seeking is active
 */
slim_int
Html5_MediaEvent_Generate_onseeking(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the browser is unable to fetch the media data for whatever reason
 */
slim_int
Html5_MediaEvent_Generate_onstalled(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when fetching the media data is stopped before it is completely loaded for whatever reason
 */
slim_int
Html5_MediaEvent_Generate_onsuspend(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the playing position has changed (like when the user fast forwards to a different point in the media)
 */
slim_int
Html5_MediaEvent_Generate_ontimeupdate(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run each time the volume is changed which (includes setting the volume to "mute")
 */
slim_int
Html5_MediaEvent_Generate_onvolumechange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
 *	\brief <h2>Generate onplaying event.</h2>
 *
 *	\param in_ctx context. 
 *	\param in_instance instance structure
 *
 *	\return successed or not
 *  \note Script to be run when the media has paused but is expected to resume (like when the media pauses to buffer more data)
 */
slim_int
Html5_MediaEvent_Generate_onwaiting(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*************************/
/* ~                   ~ */
/*************************/

/*!
	@}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* MP_PEER_H */
