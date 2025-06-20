/*          Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  RemoteAction                                            *
*  File Name           :  natremoteaction.h                                   *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module which deals with remote action requests from *
                          Panorama Agent or Comapnion Device                  *
*                                                                             *
*                                                                             *
*******************************************************************************/
#ifndef _NAT_REMOTEACTION_H_
#define _NAT_REMOTEACTION_H_

typedef struct _JNI_REMOTE_ACTION_DATA
{
    jobject data;
    jlong handle;
    jint source;
    jint actionType;
} JNI_REMOTE_ACTION_DATA;

typedef struct _JNI_REMOTE_ACTION_PDL_DATA
{
    jbyteArray fecm;
    jbyteArray pin;
    jobject locator;
    jlong offerId;
    jint purchaseRequired;
} JNI_REMOTE_ACTION_PDL_DATA;

typedef struct _JNI_REMOTE_ACTION_DEVICE_INFO
{
    jobject value;
    jint    type;
} JNI_REMOTE_ACTION_DEVICE_INFO;

typedef struct _JNI_REMOTE_ACTION_RESPONSE_EVENT
{
    jobject dataEvent;
    jobject locator;
	jobject responseobject;
    jint status;
    jint reason;
} JNI_REMOTE_ACTION_RESPONSE_EVENT;

typedef struct _JNI_APPLICATION_RESPONSE
{
    jint response_info;
} JNI_APPLICATION_RESPONSE;

typedef struct _JNI_REMOTE_ACTION_UIDIALOG_DATA
{
	jobjectArray action_string;
	jintArray action_type;
	jstring ui_dialog_title;
	jint dialog_type;
}JNI_REMOTE_ACTION_UIDIALOG_DATA;


#ifndef FEATURE_STANDARD_JNI
typedef JNI_REMOTE_ACTION_DATA* JNI_REMOTE_ACTION_DATA_REF;
#else
typedef jobject JNI_REMOTE_ACTION_DATA_REF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_REMOTE_ACTION_PDL_DATA* JNI_REMOTE_ACTION_PDL_DATA_REF;
#else
typedef jobject JNI_REMOTE_ACTION_PDL_DATA_REF;
#endif

//JNI_REMOTE_ACTION_DEV_DATA_REF
#ifndef FEATURE_STANDARD_JNI
typedef JNI_REMOTE_ACTION_DEVICE_INFO* JNI_REMOTE_ACTION_DEVICE_INFO_REF;
#else
typedef jobject JNI_REMOTE_ACTION_DEVICE_INFO_REF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_REMOTE_ACTION_RESPONSE_EVENT* JNI_REMOTE_ACTION_RESPONSE_EVENT_REF;
#else
typedef jobject JNI_REMOTE_ACTION_RESPONSE_EVENT_REF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_APPLICATION_RESPONSE* JNI_APPLICATION_RESPONSE_INFO;
#else
typedef jobject JNI_APPLICATION_RESPONSE_INFO;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef JNI_REMOTE_ACTION_UIDIALOG_DATA* JNI_REMOTE_ACTION_UIDIALOG_DATA_REF;
#else
typedef jobject JNI_REMOTE_ACTION_UIDIALOG_DATA_REF;
#endif

typedef struct _JNI_REMOTE_ACTION_STREAMPLAY_DATA
{
    jobject locator;
    jobject playbackConfig;
    jint streamType;
}JNI_REMOTE_ACTION_STREAMPLAY_DATA;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_REMOTE_ACTION_STREAMPLAY_DATA* JNI_REMOTE_ACTION_STREAMPLAY_DATA_REF;
#else
typedef jobject JNI_REMOTE_ACTION_STREAMPLAY_DATA_REF;
#endif

void com_nds_core_epg_system_remoteaction_shutdown(void);

#define NATREMOTEACTION_natSetRemoteActionCallback               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionManagerImpl_natSetRemoteActionCallback

#define NATREMOTEACTION_natGetRemoteActionData               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionManagerImpl_natGetRemoteActionData

#define NATREMOTEACTION_natSetRemoteActionStatus               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionManagerImpl_natSetRemoteActionStatus

#define NATREMOTEACTION_natSetApplicationStatus                \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionManagerImpl_natSetApplicationStatus

#define NATREMOTEACTION_natGetLocatorByType               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionStreamPlayDataImpl_natGetLocatorByType

#define NATREMOTEACTION_natGetServerUdn               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionStreamPlayDataImpl_natGetServerUdn

#define NATREMOTEACTION_natGetRemotePlaybackConfigs               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionStreamPlayDataImpl_natGetRemotePlaybackConfigs

#define NATREMOTEACTION_natGetHNDObject               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionStreamPlayDataImpl_natGetHNDObject

#define NATREMOTEACTION_natgetHNDObjectType               \
            Java_com_nds_core_epg_system_remoteaction_RemoteActionStreamPlayDataImpl_natgetHNDObjectType

#endif /* _NAT_REMOTEACTION_H_ */

