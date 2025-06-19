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
*  Project Name        :  PiP                                                 *
*  Task/Module Name    :  Native part of player context                       *
*  File Name           :  natplayercontext.h                                        *
*  Author              :  Ashwin N                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with context in JNI               *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifndef _NAT_PLAYERCONTEXT_H_
#define _NAT_PLAYERCONTEXT_H_

typedef struct _NAT_PLAYER_CONTEXT
{
    jint contextID;
} NAT_PLAYER_CONTEXT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_PLAYER_CONTEXT *JNI_PLAYER_CONTEXT_OBJREF;
#else
    typedef jobject JNI_PLAYER_CONTEXT_OBJREF;
#endif

typedef enum
{
    COMPONENT_TYPE_VIDEO  = 0x01,
    COMPONENT_TYPE_AUDIO  = 0x02,
    COMPONENT_TYPE_DATA   = 0x04,
    COMPONENT_TYPE_SUBTITLES = 0x08,
    COMPONENT_TYPE_TELETEXT  = 0x10,
    COMPONENT_TYPE_DSMCC     = 0x20
} NAT_COMPONENT_TYPE;

/*! \brief   component availability status. */
typedef enum 
{
    RUNNING_STATUS_ERROR   = 0 ,
    RUNNING_STATUS_WAITING = 2 ,
    RUNNING_STATUS_TIMEOUT = 3 ,
    RUNNING_STATUS_OK = 4
} NAT_COMPONENT_STATUS;


typedef struct _NAT_RECTANGLE
{
    jint x;
    jint y;
    jint width;
    jint height;
} NAT_RECTANGLE;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_RECTANGLE *JNI_RECTANGLE_OBJREF;
#else
    typedef jobject JNI_RECTANGLE_OBJREF;
#endif

typedef struct _NAT_PLAYER
{
    jint contextID;
    jint xConnection;
} NAT_PLAYER;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_PLAYER *JNI_PLAYER_OBJREF;
#else
    typedef jobject JNI_PLAYER_OBJREF;
#endif

typedef struct _NAT_STREAM_STATE_EVENT
{
    jint contextID;
    jint streamType;
    jint streamState;
} NAT_STREAM_STATE_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_STREAM_STATE_EVENT *JNI_STREAM_STATE_EVENT_OBJREF;
#else
    typedef jobject JNI_STREAM_STATE_EVENT_OBJREF;
#endif

typedef struct _NAT_TUNE_STATUS_EVENT
{
    jint contextID;
    jint tuneStatus;
} NAT_TUNE_STATUS_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_TUNE_STATUS_EVENT *JNI_TUNE_STATUS_EVENT_OBJREF;
#else
    typedef jobject JNI_TUNE_STATUS_EVENT_OBJREF;
#endif

typedef struct _NAT_SIGNAL_STATUS_EVENT
{
    jint contextID;
    jint signalStatus;
} NAT_SIGNAL_STATUS_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_SIGNAL_STATUS_EVENT *JNI_SIGNAL_STATUS_EVENT_OBJREF;
#else
    typedef jobject JNI_SIGNAL_STATUS_EVENT_OBJREF;
#endif


typedef struct _NAT_VIEWING_STATUS_EVENT
{
    jint contextID;
    jint messageNumber;
    jint encryptionType;
    jint viewingProblem;
    jint secondaryViewingProblem;
    jint viewingProbStreamComponentType;
} NAT_VIEWING_STATUS_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_VIEWING_STATUS_EVENT *JNI_VIEWING_STATUS_EVENT_OBJREF;
#else
    typedef jobject JNI_VIEWING_STATUS_EVENT_OBJREF;
#endif

typedef struct _NAT_BLOCKED_CHANNEL_STATUS_EVENT
{
    jint contextID;
    jint messageNumber;
} NAT_BLOCKED_CHANNEL_STATUS_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_BLOCKED_CHANNEL_STATUS_EVENT *JNI_BLOCKED_CHANNEL_STATUS_EVENT_OBJREF;
#else
    typedef jobject JNI_BLOCKED_CHANNEL_STATUS_EVENT_OBJREF;
#endif

typedef struct
    _NAT_JNI_PURCHASE_STATUS
    {
        jint purchaseStatus;
        jint reasonCode;
    }NAT_JNI_PURCHASE_STATUS;

#ifndef FEATURE_STANDARD_JNI
typedef NAT_JNI_PURCHASE_STATUS* JNI_PURCHASE_STATUS_REF;
#else
typedef jobject JNI_PURCHASE_STATUS_REF;
#endif

typedef struct _NAT_PURCHASE_STATUS_EVENT
{
    jint contextID;
    jint messageNumber;
    jint encryptionType;
    jobject purchaseStatus;
} NAT_PURCHASE_STATUS_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_PURCHASE_STATUS_EVENT *JNI_PURCHASE_STATUS_EVENT_OBJREF;
#else
    typedef jobject JNI_PURCHASE_STATUS_EVENT_OBJREF;
#endif

typedef struct _NAT_COMPONENT_STATUS_EVENT
{
    jint contextID;
    jint componentType;
    jint componentStatus;
}NAT_COMPONENT_STATUS_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_COMPONENT_STATUS_EVENT *JNI_COMPONENT_STATUS_EVENT_OBJREF;
#else
    typedef jobject JNI_COMPONENT_STATUS_EVENT_OBJREF;
#endif

typedef struct _NAT_UNKNOWN_CAS_EVENT
{
    jint contextID;
    jintArray unknownCASystemIDs;
    jint encryptionType;
} NAT_UNKNOWN_CAS_EVENT;

#ifndef FEATURE_STANDARD_JNI
    typedef NAT_UNKNOWN_CAS_EVENT *JNI_UNKNOWN_CAS_EVENT_OBJREF;
#else
    typedef jobject JNI_UNKNOWN_CAS_EVENT_OBJREF;
#endif

typedef struct _JNI_TUNE_PARAMS
{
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
    jobject switchBackAttribute;
}JNI_ADD_ON_REQUEST;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_ADD_ON_REQUEST *JNI_ADD_ON_REQUEST_OBJREF;
#else
	typedef jobject JNI_ADD_ON_REQUEST_OBJREF;
#endif


void com_nds_core_epg_playercontext_shutdown(void);

#define NATPLAYERCONTEXT_natSetSwapCallBack     \
        Java_com_nds_core_epg_playercontext_PlayerContextManagerImpl_natSetSwapCallBack

#define NATPLAYERCONTEXT_natGetNumberOfContexts     \
        Java_com_nds_core_epg_playercontext_PlayerContextManagerImpl_natGetNumberOfContexts

#define NATPLAYERCONTEXT_natGetPlayerContextArray     \
        Java_com_nds_core_epg_playercontext_PlayerContextManagerImpl_natGetPlayerContextArray

#define NATPLAYERCONTEXT_natSwapContext     \
        Java_com_nds_core_epg_playercontext_PlayerContextManagerImpl_natSwapContext

#define NATPLAYERCONTEXT_natIsValidContextID     \
        Java_com_nds_core_epg_playercontext_PlayerContextManagerImpl_natIsValidContextID

#define NATPLAYERCONTEXT_natSelect     \
        Java_com_nds_core_epg_playercontext_PlayerContextImpl_natSelect

#define NATPLAYERCONTEXT_natGetLocator     \
        Java_com_nds_core_epg_playercontext_PlayerContextImpl_natGetLocator

#define NATPLAYERCONTEXT_natStop     \
        Java_com_nds_core_epg_playercontext_PlayerContextImpl_natStop

#define NATPLAYERCONTEXT_natIsPrimary     \
        Java_com_nds_core_epg_playercontext_PlayerContextImpl_natIsPrimary

#define NATPLAYERCONTEXT_natSetVideoOutputWindow     \
        Java_com_nds_core_epg_playercontext_PlayerContextVideoControlImpl_natSetVideoOutputWindow

#define NATPLAYERCONTEXT_natEnableVideoPlane     \
        Java_com_nds_core_epg_playercontext_PlayerContextVideoControlImpl_natEnableVideoPlane

#define NATPLAYERCONTEXT_natSetZorderPIPOverOSD     \
        Java_com_nds_core_epg_playercontext_PlayerContextImpl_natSetZorderPIPOverOSD


#define NATPLAYERCONTEXT_natIsVideoPlaneEnabled     \
        Java_com_nds_core_epg_playercontext_PlayerContextVideoControlImpl_natIsVideoPlaneEnabled

#define NATPLAYERCONTEXT_natGetPlayer     \
        Java_com_nds_core_epg_playercontext_PlayerImpl_natGetPlayer

#define NATPLAYERCONTEXT_natSetPlayerContextCallback     \
        Java_com_nds_core_epg_playercontext_PlayerContextStatusHandler_natSetPlayerContextCallback

#define NATPLAYERCONTEXT_natSetPlayerEventCallback     \
        Java_com_nds_core_epg_playercontext_PlayerEventHandler_natSetPlayerEventCallback

#define NATPLAYERCONTEXT_natGetStreamStateEvent     \
        Java_com_nds_core_epg_playercontext_StreamStateEventImpl_natGetStreamStateEvent

#define NATPLAYERCONTEXT_natGetTuneStatus     \
        Java_com_nds_core_epg_playercontext_TuneStatusEventImpl_natGetTuneStatus

#define NATPLAYERCONTEXT_natGetSignalStatus     \
            Java_com_nds_core_epg_playercontext_SignalStatusEventImpl_natGetSignalStatus

#define NATPLAYERCONTEXT_natGetComponentStatus     \
        Java_com_nds_core_epg_playercontext_ComponentStatusEventImpl_natGetComponentStatus

#define NATPLAYERCONTEXT_natGetViewingStatus    \
        Java_com_nds_core_epg_playercontext_ViewingStatusEventImpl_natGetViewingStatus

#define NATPLAYERCONTEXT_natGetComponentViewingProblem  \
        Java_com_nds_core_epg_playercontext_ViewingStatusEventImpl_natGetComponentViewingProblem

#define NATPLAYERCONTEXT_natGetUnknowCASStatus  \
        Java_com_nds_core_epg_playercontext_UnknownCASEventImpl_natGetUnknowCASStatus

#define NATPLAYERCONTEXT_natGetBlockedStatus  \
        Java_com_nds_core_epg_playercontext_BlockedChannelStatusEventImpl_natGetBlockedStatus

#define NATPLAYERCONTEXT_natOverrideUserRestrictions  \
        Java_com_nds_core_epg_playercontext_PlayerContextImpl_natOverrideUserRestrictions

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
#define  NATPLAYERCONTEXT_natGetSwitchBackService \
        Java_com_nds_core_epg_playercontext_SwitchBackDataEventImpl_natGetService
#endif

#define NATPLAYERCONTEXT_natGetPurchaseStatus  \
        Java_com_nds_core_epg_playercontext_PurchaseStatusCurrentEventImpl_natGetPurchaseStatus

#define NATPLAYERCONTEXT_natGetHighestPriorityVideoguardMessage  \
        Java_com_nds_core_epg_playercontext_PlayerContextImpl_natGetHighestPriorityVideoguardMessage

#endif /* _NAT_PLAYERCONTEXT_H_ */
