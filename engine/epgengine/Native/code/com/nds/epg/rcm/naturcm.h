/*******************************************************************************
 *  Copyright (c) NDS Limited 2013
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : RCM
 *  Task/Module Name     : Unified ResourceConflictManager
 *  File Name            : naturcm.h
 *  Author               : ChinnuR
 *  Originated           : 24-11-2013
 *
 *  Description          : Native header file for conflict management module.
 *
 *******************************************************************************/
#ifndef _NAT_URCM_H_
#define _NAT_URCM_H_

typedef struct _JNI_CONFLICT_INITIATOR
{
    jobjectArray paramValue;
    jintArray paramType;
}JNI_CONFLICT_INITIATOR;

typedef struct _JNI_CONFLICT_EVENT
{
    jobject conflictInitiator;
    jint notificationType;
    jint conflictType;
}JNI_CONFLICT_EVENT;

typedef struct _JNI_CONFLICT_CONTROLLER
{
    jobject conflictInitiatorParams;
    jobject conflictActionListenerHandler;
    jobject conflictInitiatorHash;
    jobject conflictActionListener;
    jint controllerHandle;
}JNI_CONFLICT_CONTROLLER;

typedef struct _JNI_CONFLICT_STATUS
{
    jstring targetIdentifier;
    jint targetType;
    jint targetStatus;
    jint conflictTypeMask;
}JNI_CONFLICT_STATUS;

typedef struct _JNI_CONFLICT_ITEM
{
    jstring contentIdentifier;
    jint jobType;
    jint itemType;
}JNI_CONFLICT_ITEM;

typedef struct _JNI_CONFLICT_ITEM_LIST
{
    jobjectArray conflictListItems;
    jint size;
}JNI_CONFLICT_ITEM_LIST;

typedef struct _JNI_CONFLICT_SET
{
    jobject conflictItems;
    jstring targetIdentifier;
    jint targetType;
    jint setType;
    jint setIndex;
    jint conflictItemCount;
    jint requestTag;
}JNI_CONFLICT_SET;

/* support both standard and mchai VM */
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_CONFLICT_INITIATOR* JNI_CONFLICT_INITIATOR_REF;
    typedef JNI_CONFLICT_EVENT* JNI_CONFLICT_EVENT_REF;
    typedef JNI_CONFLICT_CONTROLLER* JNI_CONFLICT_CONTROLLER_REF;
    typedef JNI_CONFLICT_STATUS* JNI_CONFLICT_STATUS_REF;
    typedef JNI_CONFLICT_ITEM* JNI_CONFLICT_ITEM_REF;
    typedef JNI_CONFLICT_ITEM_LIST* JNI_CONFLICT_ITEM_LIST_REF;
    typedef JNI_CONFLICT_SET* JNI_CONFLICT_SET_REF;
#else
    typedef jobject JNI_CONFLICT_INITIATOR_REF;
    typedef jobject JNI_CONFLICT_EVENT_REF;
    typedef jobject JNI_CONFLICT_CONTROLLER_REF;
    typedef jobject JNI_CONFLICT_STATUS_REF;
    typedef jobject JNI_CONFLICT_ITEM_REF;
    typedef jobject JNI_CONFLICT_ITEM_LIST_REF;
    typedef jobject JNI_CONFLICT_SET_REF;
#endif

void com_nds_core_epg_rcm_shutdown(void);

#define NATURCM_natSetConflictEventCallback \
    Java_com_nds_core_epg_rcm_ResourceConflictManagerImpl_natSetConflictEventCallback

#define NATURCM_natIsTunerAvailable \
    Java_com_nds_core_epg_rcm_ResourceConflictManagerImpl_natIsTunerAvailable

#define NATURCM_natGetConflictCheckActionStatus \
    Java_com_nds_core_epg_rcm_ConflictCheckActionEventImpl_natGetConflictCheckActionStatus

#define NATURCM_natRetrieveConflictSets \
    Java_com_nds_core_epg_rcm_ConflictSetsRetrievalActionEventImpl_natRetrieveConflictSets

#define NATURCM_natRetrieveConflictItemList \
    Java_com_nds_core_epg_rcm_ConflictItemListImpl_natRetrieveConflictItemList

#define NATURCM_natGetConflictEventInitiatorInfo \
    Java_com_nds_core_epg_rcm_ConflictEventImpl_natGetConflictEventInitiatorInfo

#define NATURCM_natGetConflictInitiatorParamTypes \
    Java_com_nds_core_epg_rcm_ConflictEventImpl_natGetConflictInitiatorParamTypes

#define NATURCM_natFreeConflictEventNativeResource \
    Java_com_nds_core_epg_rcm_ConflictEventImpl_natFreeConflictEventNativeResource

#define NATURCM_natSetConflictActionListener \
    Java_com_nds_core_epg_rcm_ConflictControllerImpl_natSetConflictActionListener

#define NATURCM_natCheckConflict \
    Java_com_nds_core_epg_rcm_ConflictControllerImpl_natCheckConflict

#define NATURCM_natRequestConflictSets \
    Java_com_nds_core_epg_rcm_ConflictControllerImpl_natRequestConflictSets

#define NATURCM_natRequestConflictItemList \
    Java_com_nds_core_epg_rcm_ConflictControllerImpl_natRequestConflictItemList

#define NATURCM_natResolveConflictBySet \
    Java_com_nds_core_epg_rcm_ConflictControllerImpl_natResolveConflictBySet

#define NATURCM_natResolveConflictByItems \
    Java_com_nds_core_epg_rcm_ConflictControllerImpl_natResolveConflictByItems

#define NATURCM_natFreeResources \
    Java_com_nds_core_epg_rcm_ConflictControllerImpl_natFreeResources

#define NATURCM_natGetITVExitConflictEvent \
    Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetITVExitConflictEvent

#endif /* _NAT_URCM_H_*/

