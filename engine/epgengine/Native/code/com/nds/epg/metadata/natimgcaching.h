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
 ********************************************************************************
 *
 *  Project Name         : Image cache
 *  Task/Module Name     : Image cache
 *  File Name            : natimgcaching.h
 *  Author               : Ravikumara Siddappa
 *  Originated           :
 *
 *  Description          : Native header file for image cache module.
 *
 *******************************************************************************/
#ifndef _NAT_IMGCACHING_H_
#define _NAT_IMGCACHING_H_

typedef struct _JNI_IMAGE_CONTENT_REQUEST
{
    jobject reqInfo;
    jobject paramBag;
    jobject reqListener;
    jobject handler;
    jlong reqHandle;
    jboolean reqInProgress;
}JNI_IMAGE_CONTENT_REQUEST;

typedef struct _JNI_IMAGE_CONTENT_INPUT
{
    jobject locator;
    jstring dataUrl;
}JNI_IMAGE_CONTENT_INPUT;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_IMAGE_CONTENT_REQUEST * JNI_IMAGE_CONTENT_REQUEST_OBJREF;
    typedef JNI_IMAGE_CONTENT_INPUT * JNI_IMAGE_CONTENT_INPUT_OBJREF;
#else
    typedef jobject JNI_IMAGE_CONTENT_REQUEST_OBJREF;
    typedef jobject JNI_IMAGE_CONTENT_INPUT_OBJREF;
#endif

void com_nds_core_epg_metadata_imagecaching_shutdown(void);

/* Native methods of MetadataManagerImpl */
#define NATIMGCACHING_natGetDatabaseLoadStatus \
    Java_com_nds_core_epg_metadata_MetadataManagerImpl_natGetDataBaseLoadStatus

#ifdef ENABLE_FEATURE_VOD_PHASE3
/* Native methods of MetadataManagerImpl to register DB download status callback*/
#define NATIMGCACHING_natSetDBStatusHandlerCallBack \
    Java_com_nds_core_epg_metadata_MetadataDatabaseRequest_natSetDBStatusHandlerCallBack

#define NATIMGCACHING_natRequestDatabaseLoad \
        Java_com_nds_core_epg_metadata_MetadataDatabaseRequest_natRequestDatabaseLoad
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/* Native methods of ImageContentRequestImpl */
#define NATIMGCACHING_natSendImageContentRequest \
    Java_com_nds_core_epg_metadata_ImageContentRequestImpl_natSendImageContentRequest

#define NATIMGCACHING_natCancelImageContentRequest \
    Java_com_nds_core_epg_metadata_ImageContentRequestImpl_natCancelImageContentRequest

/* Native methods of ImageContentRequestImpl */
#define NATIMGCACHING_natGetImageContentData \
    Java_com_nds_core_epg_metadata_MetadataDescriptorListImpl_natGetImageContentData

/* Native methods of MetadataManagerImpl */
#define NATIMGCACHING_natGetSpaceAvailableStatusForCaching \
    Java_com_nds_core_epg_metadata_MetadataManagerImpl_natGetSpaceAvailableStatusForCaching

#endif
