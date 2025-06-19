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
*  Task/Module Name    :  Native part of PDL Session Module                   *
*  File Name           :  natsession.h                                        *
*  Author              :  Jharana Vasavada		                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Sessions                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.8  $$Author:   ramarajb  $$Date:   25 Sep 2006 22:26:32  $  *
*                                                                             *
******************************************************************************/

#ifndef _NAT_SESSION_H_
#define _NAT_SESSION_H_

/*
typedef struct _JNI_PDL_SETTINGS
    {

        jint jMaxRetries;
        jint jMaxSessionsAllowed;
        jint jMode;
        jint jNotificationFrequencySize;
        jint jMinNotificationFrequencyTime;
        jint jMaxNotificationFrequencyTime;

    }JNI_PDL_SETTINGS;*/

typedef struct _JNI_PDL_SETTINGS
    {

        jint maxRetries;
        jint maxSessionsAllowed;
        jint mode;
        jint notificationFrequencySize;
        jint minNotificationFrequencyTime;
        jint maxNotificationFrequencyTime;
	 	jint commitMask;
    jint retryDelayAfterMaxRetries;
	 	jboolean retryFailedFlag;
    }JNI_PDL_SETTINGS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_PDL_SETTINGS* JNI_PDL_SETTINGS_REF;
#else
typedef jobject JNI_PDL_SETTINGS_REF;
#endif



/*
typedef struct _JNI_SESSION_CONFIG
    {

        jint jProgramID;
        jint jStartType;
        jint jQueueOption;
        jint jConfigInfo;

    }JNI_SESSION_CONFIG;
*/

typedef struct _JNI_SESSION_CONFIG
    {

        jint programID;
        jint startType;
        jint queueOption;
        jint configInfo;

    }JNI_SESSION_CONFIG;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SESSION_CONFIG* JNI_SESSION_CONFIG_REF;
#else
typedef jobject JNI_SESSION_CONFIG_REF;
#endif

/*
typedef struct _JNI_SESSION_INFO
    {

        jint jSessionID;
        jint jProgramID;
        jint jSessionType;

    }JNI_SESSION_INFO;*/

typedef struct _JNI_SESSION_INFO
    {

        jint sessionID;
        jint programID;
        jint sessionType;

    }JNI_SESSION_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SESSION_INFO* JNI_SESSION_INFO_REF;
#else
typedef jobject JNI_SESSION_INFO_REF;
#endif

/*
typedef struct _JNI_SESSION_LIST_FILTER
    {

        jint jFilterType;
        jint jSortOrder;

    }JNI_SESSION_LIST_FILTER;*/

typedef struct _JNI_SESSION_LIST_FILTER
    {

        jint sessionFilterType;
        jint sessionSortOrder;

    }JNI_SESSION_LIST_FILTER;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_SESSION_LIST_FILTER* JNI_SESSION_LIST_FILTER_REF;
#else
typedef jobject JNI_SESSION_LIST_FILTER_REF;
#endif

#define NATSESSION_SetPDLSettings	\
		Java_com_nds_core_epg_session_SessionManagerImpl_natSetPDLSettings

#define NATSESSION_GetPDLSettings	\
		Java_com_nds_core_epg_session_SessionManagerImpl_natGetPDLSettings

#define NATSESSION_SetPDLPlaybackSettings	\
		Java_com_nds_core_epg_session_SessionManagerImpl_natSetPDLPlaybackSettings

#define NATSESSION_GetPDLPlaybackSettings	\
		Java_com_nds_core_epg_session_SessionManagerImpl_natGetPDLPlaybackSettings

#define NATSESSION_GetSessionProperty			\
		Java_com_nds_core_epg_session_SessionInfoImpl_natGetSessionProperty

#define NATSESSION_GetSessionInfo			\
		Java_com_nds_core_epg_session_SessionInfoImpl_natGetSessionInfo

#define NATSESSION_natIPSessionOperation				\
		Java_com_nds_core_epg_session_SessionImpl_natIPSessionOperation

#define NATSESSION_natCreateIPSession				\
		Java_com_nds_core_epg_session_SessionImpl_natCreateIPSession

#define NATSESSION_natCreateSessionList				\
		Java_com_nds_core_epg_session_SessionListImpl_natCreateSessionList

#define NATSESSION_natGetSessionList				\
		Java_com_nds_core_epg_session_SessionListImpl_natGetSessionList

#define	NATSESSION_natDestroySessionList			\
		Java_com_nds_core_epg_session_SessionListImpl_natDestroySessionList

#define	NATSESSION_natSetSessionStatusCallback		\
		Java_com_nds_core_epg_session_SessionManagerImpl_natSetSessionStatusCallback

#define NATSESSION_natGetSessionID					\
		Java_com_nds_core_epg_session_SessionManagerImpl_natGetSessionID

#define NATSESSION_natGetDownloadDisableReason		\
		Java_com_nds_core_epg_session_SessionManagerImpl_natGetDownloadDisableReason

#define NATSESSION_natIsDownloadDisabled			\
		Java_com_nds_core_epg_session_SessionManagerImpl_natIsDownloadEnabled

#define NATSESSION_natGetSessionManagerState		\
		Java_com_nds_core_epg_session_SessionManagerImpl_natGetSessionManagerState

#define NATSESSION_natEnableDownloadSessions		\
		Java_com_nds_core_epg_session_SessionManagerImpl_natEnableDownloadSessions

#define NATSESSION_natGetMSPSessionInitStatus		\
		Java_com_nds_core_epg_session_SessionManagerImpl_natGetMSPSessionInitStatus

#endif /* _NAT_SESSION_H_ */

