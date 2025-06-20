/*******************************************************************************
 *  Copyright (c) NDS Limited 2012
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
 *  Project Name         : nPVR
 *  Task/Module Name     : Unified Planner
 *  File Name            : natppm.h
 *  Author               : ShrinivasK
 *  Originated           : 20-08-2012
 *
 *  Description          : Native header file for planner manager module.
 *
 *******************************************************************************/
#ifndef _NAT_PPM_H_
#define _NAT_PPM_H_

typedef struct _JNI_PLANNER_REQUEST
{
    jobject reqInfo;
    jobject reqListener;
    jobject handler;
    jlong reqHandle;
    /*Because of padding in java boolean jint is being used in Native*/
    jint reqInProgress;
} JNI_PLANNER_REQUEST;

typedef struct _JNI_UPLANNER_REQUEST_INFO
{
    jobject reqDataTable;
    jobject reqData;
    jint reqType;
} JNI_PLANNER_REQUEST_INFO;

typedef struct _JNI_PPM_REQ_DATA
{
    jobjectArray requestParamData;
    jintArray reqParamType;
} JNI_PLANNER_REQUEST_DATA;

typedef struct _JNI_PLANNER_SESSION_CONFIG
{
    jint sessionStartType;
    jint sessionQueueOption;
    jint sessionConfigInfo;
    jint startTime;
    jint sessionType;
} JNI_PLANNER_SESSION_CONFIG;

typedef struct _JNI_PLANNER_SESSION_CONTROL_DATA
{
    jint operationType;
    jint startOption;
    jint suspendReason;
    jint stopOption;
} JNI_PLANNER_SESSION_CONTROL_DATA;

typedef struct _JNI_PLANNER_TBR_INFO
{
    jobject title;
    jint startTime;
    jint endTime;
    jint duration;
    jint frequency;
    jint numberOfRecordings;
    jint selectDays;
} JNI_PLANNER_TBR_INFO;

/* support both standard and mchai VM */
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_PLANNER_REQUEST *JNI_PLANNER_REQUEST_REF;
    typedef JNI_PLANNER_REQUEST_INFO *JNI_PLANNER_REQUEST_INFO_REF;
    typedef JNI_PLANNER_REQUEST_DATA *JNI_PLANNER_REQUEST_DATA_REF;
    typedef JNI_PLANNER_TBR_INFO *JNI_PLANNER_TBR_INFO_REF;
    typedef JNI_PLANNER_SESSION_CONFIG *JNI_PLANNER_SESSION_CONFIG_REF;
    typedef JNI_PLANNER_SESSION_CONTROL_DATA *JNI_PLANNER_SESSION_CONTROL_DATA_REF;
#else
    typedef jobject JNI_PLANNER_REQUEST_REF;
    typedef jobject JNI_PLANNER_REQUEST_INFO_REF;
    typedef jobject JNI_PLANNER_REQUEST_DATA_REF;
    typedef jobject JNI_PLANNER_TBR_INFO_REF;
    typedef jobject JNI_PLANNER_SESSION_CONFIG_REF;
    typedef jobject JNI_PLANNER_SESSION_CONTROL_DATA_REF;
#endif

void com_nds_core_epg_ppm_shutdown(void);

#define NATPPM_natCreatePlannerRequest \
    Java_com_nds_core_epg_ppm_PlannerRequestImpl_natCreatePlannerRequest

#define NATPPM_natSend \
    Java_com_nds_core_epg_ppm_PlannerRequestImpl_natSend

#define NATPPM_natDestroy \
    Java_com_nds_core_epg_ppm_PlannerRequestImpl_natDestroy

#define NATPPM_natSetPlannerRequestNotificationCallback \
    Java_com_nds_core_epg_ppm_PlannerRequestImpl_natSetPlannerRequestNotificationCallback

#define NATPPM_natSetPPMNotificationCallBack \
     Java_com_nds_core_epg_ppm_PlannerManagerImpl_natSetPPMNotificationCallback

#define NATPPM_natDispose \
    Java_com_nds_core_epg_ppm_PlannerRequestImpl_natDispose

#endif
