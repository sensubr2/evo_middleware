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
#ifndef _NAT_CORE_STREAM_H_
#define _NAT_CORE_STREAM_H_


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

/*Jni Structure for Audio Track List Object */
typedef struct _JNI_TRACKLIST
{
    jint    type;
    jint    xConn;
    jint    size;
    jint    currentIndex;
}JNI_TRACKLIST;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_TRACKLIST * JNI_TRACKLIST_OBJREF;
#else
	typedef jobject JNI_TRACKLIST_OBJREF;
#endif

/* Audio and Subtitle track related */

#define NATCORESTREAM_natInitaliseAudioTrack        \
        Java_com_nds_core_stream_internal_AudioTrackImpl_natInitaliseAudioTrack

#define NATCORESTREAM_natSetAudioTrackActive        \
        Java_com_nds_core_stream_internal_AudioTrackImpl_natSetAudioTrackActive

#define NATCORESTREAM_natGetAudioTrackCount         \
        Java_com_nds_core_stream_internal_TrackListImpl_natGetAudioTrackCount

#define NATCORESTREAM_natSeekActiveAudioTrack       \
        Java_com_nds_core_stream_internal_TrackListImpl_natSeekActiveAudioTrack

#define NATCORESTREAM_natGetCurrentStream		\
        Java_com_nds_core_stream_internal_TrackListImpl_natGetCurrentStream


#endif /* _NAT_CORE_STREAM_H_ */


