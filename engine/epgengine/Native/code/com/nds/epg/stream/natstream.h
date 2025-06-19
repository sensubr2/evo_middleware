/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Stream Module                        *
*  File Name           :  natStream.h                                         *
*  Author              :  Santoshk                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.6  $$Author:   sujaln  $$Date:   Apr 09 2007 16:44:52  $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_STREAM_H_
#define _NAT_STREAM_H_


/* PPC Error status values, direct mapping with XTV values */
#define JNI_STATUS_NOT_AVAILABLE                            (-4)
#define JNI_STATUS_NO_SUCH_EVENT							(-21)
#define JNI_STATUS_INVALID_HANDLE							(-42)
#define JNI_STATUS_NOT_DOWNLOAD_EVENT 				       (-43)
#define JNI_STATUS_LIST_FULL								(-53)
#define JNI_STATUS_ALREADY_ENOUGH_CONTENT_TO_PLAY 		(-109)

/*Jni Structure for Audio and Subtitle track*/

typedef struct _JNI_TRACK
{
    jobject   iso639lang ;
    jint        index;
    jint        xConn;
    jint        isActive;
    jint        trackType;
    jint 	   componentTag;
    jint 	   trackComponentType;
}JNI_TRACK;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_TRACK * JNI_TRACK_OBJREF;
#else
	typedef jobject JNI_TRACK_OBJREF;
#endif

typedef struct _JNI_SUBTITLE_TRACK
{
    jobject iso639lang;
    jint    index;
    jint    xConn;
    jint    isActive;
    jint    trackType;
    jint    componentTag;
    jint    trackComponentType;

    /* Added for storing subtitle type (Normal/Hard of Hearing) */
    jint    subtitleType;
}JNI_SUBTITLE_TRACK;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_SUBTITLE_TRACK * JNI_SUBTITLE_TRACK_OBJREF;
#else
	typedef jobject JNI_SUBTITLE_TRACK_OBJREF;
#endif

/*Jni Structure for Stream Object */

typedef struct _JNI_STREAM
{
    jint    type;
    jint    xConnection;
}JNI_STREAM;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_STREAM * JNI_STREAM_OBJREF;
#else
	typedef jobject JNI_STREAM_OBJREF;
#endif

typedef struct
    _JNI_PLAYBACK_CONFIG
    {
        jbyteArray fecm;
        jlong offerId;
	jint catalogId;
        jint speed;
        jint offset;
        jint position;
        jint ledMode;
        jint encryptionScheme;
        jint pbConfigMask;
        jint previewMode;/*because of padding jint being used*/
        jint catchup;
    }JNI_PLAYBACK_CONFIG;

/* jni structure for serialisations of current running Video parameter data*/
typedef struct
    _JNI_VIDEO_CONFIG
    {
        jint		horzResolution;
        jint		vertResolution;
        jint		aspectRatio;
        jint 		frameRate;
        jboolean	isLineStdAllowed;
    } JNI_VIDEO_CONFIG;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_VIDEO_CONFIG *JNI_VIDEO_CONFIG_OBJREF;
	typedef JNI_PLAYBACK_CONFIG * JNI_PLAYBACK_CONFIG_OBJREF;
#else
	typedef jobject JNI_VIDEO_CONFIG_OBJREF;
	typedef jobject JNI_PLAYBACK_CONFIG_OBJREF;
#endif


typedef struct
	_JNI_PPB_CONFIG
	{
		jint mode;
		jint offset;

	}JNI_PPB_CONFIG;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_PPB_CONFIG * JNI_PPB_CONFIG_OBJREF;
#else
	typedef jobject JNI_PPB_CONFIG_OBJREF;
#endif

typedef struct _JNI_TUNE_PARAMS
{
    jint offsetType;
    jint offsetValue;
    jint tuneParamMask;
    jboolean forceTune;
}JNI_TUNE_PARAMS;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_TUNE_PARAMS *JNI_TUNE_PARAMS_OBJREF;
#else
	typedef jobject JNI_TUNE_PARAMS_OBJREF;
#endif

typedef struct _JNI_SWITCH_BACK_ATTRIBUTE
{
    jobject servLoc;
}JNI_SWITCH_BACK_ATTRIBUTE;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_SWITCH_BACK_ATTRIBUTE *JNI_SWITCH_BACK_ATTRIBUTE_OBJREF;
#else
	typedef jobject JNI_SWITCH_BACK_ATTRIBUTE_OBJREF;
#endif

typedef struct _JNI_ADD_ON_REQUEST
{
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
    jobject switchBackAttribute;
#endif
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
    jobject deliveryDesc;
#endif
    jint attributeType;
}JNI_ADD_ON_REQUEST;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_ADD_ON_REQUEST *JNI_ADD_ON_REQUEST_OBJREF;
#else
	typedef jobject JNI_ADD_ON_REQUEST_OBJREF;
#endif


typedef struct
    _JNI_CHANNEL_INFO
    {
        jint    videoPID	;
        jint    audioPID	;
        jint    subtitlePID;
        jint	   pcrPID      ;
    } JNI_CHANNEL_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_CHANNEL_INFO * JNI_CHANNEL_INFO_OBJREF;
#else
	typedef jobject JNI_CHANNEL_INFO_OBJREF;
#endif



typedef struct
	_JNI_MUSIC_EVENT_INFO
	{
		jstring		songTitle;
		jstring		artistName;
		jstring		labelName;
		jstring		albumName;
	} JNI_MUSIC_EVENT_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_MUSIC_EVENT_INFO * JNI_MUSIC_EVENT_INFO_OBJREF;
#else
	typedef jobject JNI_MUSIC_EVENT_INFO_OBJREF;
#endif




typedef struct
	_JNI_LANGUAGE_OVERRIDE_FILTER
{
	jstring     isoLang;				/* ISO language code 						*/
	jint        trackType; 		/* Sub Component Type 						*/
	jint        overridenSelectionType;	/* Selction type 						*/
	jint        index;					/* Selection index if selction type is base on Index 	*/
} JNI_LANGUAGE_OVERRIDE_FILTER;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_LANGUAGE_OVERRIDE_FILTER * JNI_LANGUAGE_OVERRIDE_FILTER_OBJREF;
#else
	typedef jobject JNI_LANGUAGE_OVERRIDE_FILTER_OBJREF;
#endif

typedef struct
    _JNI_SUBTITLE_TRACK_FILTER
{
    jint    listTypeMask;
    jint    trackTypeMask;
    jint    subTypeMask;
} JNI_SUBTITLE_TRACK_FILTER;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_SUBTITLE_TRACK_FILTER * JNI_SUBTITLE_TRACK_FILTER_OBJREF;
#else
	typedef jobject JNI_SUBTITLE_TRACK_FILTER_OBJREF;
#endif

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
typedef struct
    _JNI_STREAM_CONTENT_INFO
{
    jobjectArray value;
    jintArray id;
    jint    numElement;
    jint    streamComponentType;
} JNI_STREAM_CONTENT_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_STREAM_CONTENT_INFO * JNI_STREAM_CONTENT_INFO_OBJREF;
#else
	typedef jobject JNI_STREAM_CONTENT_INFO_OBJREF;
#endif
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

#ifdef FEATURE_MEDIA_GATEWAY
typedef struct
    _JNI_STREAM_FOLLOW_ME_INFO
    {
        jint position;
        jint isInitiated;
    } JNI_STREAM_FOLLOW_ME_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_STREAM_FOLLOW_ME_INFO *JNI_STREAM_FOLLOW_ME_INFO_OBJREF;
#else
    typedef jobject JNI_STREAM_FOLLOW_ME_INFO_OBJREF;
#endif
#endif /*FEATURE_MEDIA_GATEWAY*/

/* Audio and Subtitle track related */

#define NATSTREAM_natInitaliseAudioTrack        \
        Java_com_nds_core_epg_stream_AudioTrackImpl_natInitaliseAudioTrack

#define NATSTREAM_natSetAudioTrackActive        \
        Java_com_nds_core_epg_stream_AudioTrackImpl_natSetAudioTrackActive

#define NATSTREAM_natGetAudioTrackCount         \
        Java_com_nds_core_epg_stream_AudioTrackListImpl_natGetAudioTrackCount

#define NATSTREAM_natSeekActiveAudioTrack       \
        Java_com_nds_core_epg_stream_AudioTrackListImpl_natSeekActiveAudioTrack

#define NATSTREAM_natInitaliseSubtitleTrack     \
        Java_com_nds_core_epg_stream_SubtitleTrackImpl_natInitaliseSubtitleTrack

#define NATSTREAM_natSetSubtitleTrackActive     \
        Java_com_nds_core_epg_stream_SubtitleTrackImpl_natSetSubtitleTrackActive

#define NATSTREAM_natGetSubtitleTrackIndexes      \
        Java_com_nds_core_epg_stream_SubtitleTrackListImpl_natGetSubtitleTrackIndexes

#define NATSTREAM_natSeekActiveSubtitleTrack    \
        Java_com_nds_core_epg_stream_SubtitleTrackListImpl_natSeekActiveSubtitleTrack

/* PVR Features related     */

#define NATSTREAM_natGetNumOfEventsInRB         \
        Java_com_nds_core_epg_stream_StreamImpl_natGetNumOfEventsInRB

#define NATSTREAM_natGetNumOfEventsToSaveFromRB \
        Java_com_nds_core_epg_stream_StreamImpl_natGetNumOfEventsToSaveFromRB

#define NATSTREAM_natGetPosition                \
        Java_com_nds_core_epg_stream_StreamImpl_natGetPosition
        
#define NATSTREAM_natGetPositionEX                \
			Java_com_nds_core_epg_stream_StreamImpl_natGetPositionEX

#define NATSTREAM_natGetServiceLocator                 \
        Java_com_nds_core_epg_stream_StreamImpl_natGetServiceLocator

#define NATSTREAM_natGetLastTuneRequestedServiceLocator                 \
        Java_com_nds_core_epg_stream_StreamImpl_natGetLastTuneRequestedServiceLocator

#define NATSTREAM_natGetStream                  \
        Java_com_nds_core_epg_stream_StreamImpl_natGetStream

#define NATSTREAM_natIsInRBDepth                \
        Java_com_nds_core_epg_stream_StreamImpl_natIsInRBDepth

#define NATSTREAM_natSetPosition                \
        Java_com_nds_core_epg_stream_StreamImpl_natSetPosition

#define NATSTREAM_natGetSpeed                   \
        Java_com_nds_core_epg_stream_StreamImpl_natGetSpeed

#define NATSTREAM_natSetSpeed                   \
        Java_com_nds_core_epg_stream_StreamImpl_natSetSpeed

#define NATSTREAM_natStopStreaming              \
        Java_com_nds_core_epg_stream_StreamImpl_natStopStreaming

#define NATSTREAM_natSetVideoStopMode    \
            Java_com_nds_core_epg_stream_StreamImpl_natSetVideoStopMode
#define NATSTREAM_natGetEndOffset              \
        Java_com_nds_core_epg_stream_StreamImpl_natGetEndOffset

#define NATSTREAM_natGetStartOffset              \
		Java_com_nds_core_epg_stream_StreamImpl_natGetStartOffset

#define NATSTREAM_natGetStartTime              \
		Java_com_nds_core_epg_stream_StreamImpl_natGetStartTime

#define NATSTREAM_natGetDuration                \
        Java_com_nds_core_epg_stream_StreamImpl_natGetDuration

#define NATSTREAM_natCatchupLive                       \
        Java_com_nds_core_epg_stream_StreamImpl_natCatchupLive

#define NATSTREAM_natGetCurrentComponentStatus          \
        Java_com_nds_core_epg_stream_StreamImpl_natGetCurrentComponentStatus
#define NATSTREAM_natGetCurrentDecoderLocator          \
        Java_com_nds_core_epg_stream_StreamImpl_natGetCurrentDecoderLocator

#define NATSTREAM_natIsShowing                  \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natIsShowing

#define NATSTREAM_natSetReviewBufferDuration    \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetReviewBufferDuration

#define NATSTREAM_natTune                       \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natTune

#define NATSTREAM_natPlaybackConfig                   \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natPlaybackConfig

#define NATSTREAM_natIsRBEventsUnsaved	\
		Java_com_nds_core_epg_stream_StreamImpl_natIsRBEventsUnsaved
/* Notifications for change in stream status    */

#define NATSTREAM_natSetStreamPositionCallback  \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetStreamPositionCallback

#define NATSTREAM_natSetStreamSpeedCallback     \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetStreamSpeedCallback

#define NATSTREAM_natSetStreamStateCallback     \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetStreamStateCallback

#define NATSTREAM_natSetStreamTuneStateCallback     \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetStreamTuneStateCallback

#define NATSTREAM_natSetStreamUpdateCallback     \
               Java_com_nds_core_epg_stream_StreamManagerImpl_natSetStreamUpdateCallback

#define NATSTREAM_natSetRBCallback     \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetRBCallback

#define NATSTREAM_natStopAVDecoding    \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natStopAVDecoding

#define NATSTREAM_natStartAVDecoding    \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natStartAVDecoding

#define NATSTREAM_natGetStreamVideoParameter    \
        Java_com_nds_core_epg_stream_StreamVideoCompInfoImpl_natGetStreamVideoParameter

#define NATSTREAM_natSetTuneRequestHandlerCallback                      \
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetTuneRequestHandlerCallback


#define NATSTREAM_natIsPlaybackPossible		\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natIsPlaybackPossible

#define NATSTREAM_natDestoryMonitor			\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natDestoryMonitor

#define NATSTREAM_natCreateMonitor			\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natCreateMonitor


#define NATSTREAM_natSetStreamMonitorCallBack	\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natSetStreamMonitorCallback

#define NATSTREAM_natDisplaySubtitles			\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natDisplaySubtitles

#define NATSTREAM_natEnableComponent			\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natEnableComponent

#define NATSTREAM_natUpdateComponent			\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natUpdateComponent

#define NATSTREAM_natGetChannelInfo		\
    		Java_com_nds_core_epg_stream_ChannelInfoImpl_natGetChannelInfo

#define	NATSTREAM_natIsMacroVisionEnabled			\
		Java_com_nds_core_epg_stream_StreamImpl_natIsMacroVisionEnabled

#define NATSTREAM_natGetContentDeliveryType \
    Java_com_nds_core_epg_stream_StreamImpl_natGetContentDeliveryType

#define NATSTREAM_natGetStreamComponentInfoSize         \
        Java_com_nds_core_epg_stream_StreamImpl_natGetStreamComponentInfoSize

#define NATSTREAM_natInitializeStreamContentInfo \
        Java_com_nds_core_epg_stream_StreamContentInfoImpl_natInitializeStreamContentInfo

#define NATSTREAM_natEnableStreams			\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natEnableStreams

void com_nds_core_epg_stream_shutdown(void);

#define NATSTREAM_natSelectOverrideAudioLanguage 		\
		Java_com_nds_core_epg_stream_AudioTrackImpl_natSelectOverrideAudioLanguage

#define NATSTREAM_natSelectOverrideLanguage 		\
		Java_com_nds_core_epg_stream_TrackImpl_natSelectOverrideLanguage

#define NATSTREAM_natGetComponentDescription    \
		Java_com_nds_core_epg_stream_TrackImpl_natGetDescription

#define NATSTREAM_natGetMusicEventInfo		\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natGetMusicEventInfo

#define NATSTREAM_natGetTuneStatus		\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natGetTuneStatus

#define NATSTREAM_natGetCurrentStreamState		\
        Java_com_nds_core_epg_stream_StreamManagerImpl_natGetCurrentStreamState

#define NATSTREAM_natSetMDMRequestStatus		\
        Java_com_nds_core_epg_stream_StreamManagerImpl_natSetMDMRequestStatus

#define NATSTREAM_natIsMetadataRequested		\
        Java_com_nds_core_epg_stream_StreamManagerImpl_natIsMetadataRequested

STATUS NATSTREAM_SerializePlaybackConfigsFromEngineConfigs
    (NatEnv* env, jobject jObjplaybackConfig, PLAY_CONFIG_PARAM *playbackConfigParam);

#define NATSTREAM_natGetTimeForReadyToPlayback  \
        Java_com_nds_core_epg_stream_StreamMonitorImpl_natGetTimeForReadyToPlayback

#define NATSTREAM_natSelectOverrideLanguageInAdvance 		\
		Java_com_nds_core_epg_stream_StreamManagerImpl_natSelectOverrideLanguageInAdvance

#define NATSTREAM_natGetSwitchBackService    \
    Java_com_nds_core_epg_stream_SwitchBackDataEventImpl_natGetService

#define NATSTREAM_natSetSwitchBackCallback   \
    Java_com_nds_core_epg_stream_StreamManagerImpl_natSetSwitchBackCallback

#define NATSTREAM_natIsSwitchBackValid    \
    Java_com_nds_core_epg_stream_StreamManagerImpl_natIsSwitchBackValid

#ifdef FEATURE_MEDIA_GATEWAY
#define NATSTREAM_natInitiateStreamFollowMe   \
    Java_com_nds_core_epg_stream_StreamImpl_natInitiateStreamFollowMe

#define NATSTREAM_natGetStreamFollowMeInfo    \
    Java_com_nds_core_epg_stream_StreamManagerImpl_natGetStreamFollowMeInfo
#endif /*FEATURE_MEDIA_GATEWAY*/

#define NATSTREAM_natSetStreamOffsetReachedCallback    \
    Java_com_nds_core_epg_stream_StreamManagerImpl_natSetStreamOffsetReachedCallback

#ifdef FEATURE_USB_CAM
#define NATSTREAM_natIsCAMServiceTuned    \
	Java_com_nds_core_epg_stream_StreamImpl_natIsCAMServiceTuned
#endif /*FEATURE_USB_CAM*/

#endif /* _NAT_STREAM_H_ */


