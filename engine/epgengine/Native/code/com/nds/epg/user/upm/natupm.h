/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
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
 *******************************************************************************
 *
 *  Project Name         : User Profile Manager
 *  Task/Module Name     : User Profile Manager
 *  File Name            : natupm.c
 *  Author               : Devendhiran Subbaiah
 *  Originated           : 
 *
 *  Description          : Native header file for user profile management.
 *
 ******************************************************************************/

#ifndef _NAT_UPM_H_
#define _NAT_UPM_H_

/* JNI mappings */
typedef struct _JNI_USER_PROFILE_REQUEST
{
    jobjectArray property;
    jobject reqListener;
    jobject handler;
    jlong requestHandle;
    jint requestType;
    jint requestState;
} JNI_USER_PROFILE_REQUEST;

typedef struct _JNI_USER_PROFILE_PROPERTY
{
    jobject requestHashTable;
    jobject filter;
    jobject propertyValue;
    jint propertyType;
} JNI_USER_PROFILE_PROPERTY;

typedef struct _JNI_USER_PROFILE_RESPONSE
{
    jobjectArray propertyDesc;
    int status;
} JNI_USER_PROFILE_RESPONSE;

typedef struct _JNI_USER_PROFILE_PROPERTY_DESCRIPTION
{
    jobject property;
    jint status;
} JNI_USER_PROFILE_PROPERTY_DESCRIPTION;

typedef struct _JNI_FILTER_DATA
{
    jobjectArray data;
    jintArray type;
} JNI_FILTER_DATA;

typedef struct _JNI_SERVER_INFO
{
    jint type;
} JNI_SERVER_INFO;

typedef struct _JNI_SUBSCRIPTION_INFO
{
    jint status;
} JNI_SUBSCRIPTION_INFO;

/* JNI mapping for the Java class */
#ifndef FEATURE_STANDARD_JNI
typedef JNI_USER_PROFILE_REQUEST* JNI_USER_PROFILE_REQUEST_REF;
typedef JNI_USER_PROFILE_PROPERTY* JNI_USER_PROFILE_PROPERTY_REF;
typedef JNI_USER_PROFILE_RESPONSE* JNI_USER_PROFILE_RESPONSE_REF;
typedef JNI_USER_PROFILE_PROPERTY_DESCRIPTION* JNI_USER_PROFILE_PROPERTY_DESCRIPTION_REF;
typedef JNI_FILTER_DATA* JNI_FILTER_DATA_REF;
typedef JNI_SERVER_INFO* JNI_SERVER_INFO_REF;
typedef JNI_SUBSCRIPTION_INFO* JNI_SUBSCRIPTION_INFO_REF;
#else
typedef jobject JNI_USER_PROFILE_REQUEST_REF;
typedef jobject JNI_USER_PROFILE_PROPERTY_REF;
typedef jobject JNI_USER_PROFILE_RESPONSE_REF;
typedef jobject JNI_USER_PROFILE_PROPERTY_DESCRIPTION_REF;
typedef jobject JNI_FILTER_DATA_REF;
typedef jobject JNI_SERVER_INFO_REF;
typedef jobject JNI_SUBSCRIPTION_INFO_REF;
#endif /* ! FEATURE_STANDARD_JNI */

void com_nds_core_epg_upm_shutdown(void);

/* Native method prototypes for UserProfileRequestImpl class functions */
#define NATUPM_natSend \
    Java_com_nds_core_epg_user_upm_UserProfileRequestImpl_natSend

#define NATUPM_natCancel \
    Java_com_nds_core_epg_user_upm_UserProfileRequestImpl_natCancel

#define NATUPM_natDestroy \
    Java_com_nds_core_epg_user_upm_UserProfileRequestImpl_natDestroy


/* Native method prototypes for UserProfileResponseImpl class functions */
#define NATUPM_natGetUserProfileResponse \
    Java_com_nds_core_epg_user_upm_UserProfileResponseImpl_natGetUserProfileResponse

#define NATUPM_natFillPropertyDescriptionInfo \
    Java_com_nds_core_epg_user_upm_UserProfileProviderImpl_natFillPropertyDescriptionInfo

#define NATUPM_natSetPropertyChangeCallback \
    Java_com_nds_core_epg_user_upm_UserProfileProviderImpl_natSetPropertyChangeCallback
#endif /* _NAT_UPM_H_ */

