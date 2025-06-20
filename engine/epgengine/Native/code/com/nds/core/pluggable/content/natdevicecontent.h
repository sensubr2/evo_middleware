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
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of Device Content Module                *
*  File Name           :  NatDeviceContent.h                                  *
*  Author              :  Sairam G                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.10  $$Author:   Sairam G  $$Date:   Jan 04 2018 16:23:34  $ *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_USB_MEDIAPLAYBACK_SUPPORT

#ifndef _NAT_DEVICE_CONTENT_H_
#define _NAT_DEVICE_CONTENT_H_

typedef struct _JNI_CONTENT_QUERY_
{
    jstring path;
    jint fileType;
    jint sortType;
    jint sortOrder;
}JNI_CONTENT_QUERY;

typedef struct _JNI_CONTENT_LIST_INFO_
{
    jint size;
    jint lastRet;
    jint listIndex;
    jint listId;
}JNI_CONTENT_LIST_INFO;

typedef struct _JNI_DEVICE_INFO_
{
    jstring name;
    jint busType;
    jint deviceType;
    jint deviceHandle;
    jint lastError;
    jint lastErrorReason;
}JNI_DEVICE_INFO;

typedef struct _JNI_FOLDER_INFO_
{
    jstring name;
    jint type;
    jint isEmpty;
}JNI_FOLDER_INFO;

typedef struct _JNI_MEDIA_FILE_INFO_
{
    jstring name;
    jint type;
    jint fileType;
}JNI_MEDIA_FILE_INFO;

typedef struct _FOLDER_INFO_
{
    UBYTE *name;
    ULONG type;
    ULONG isEmpty;
}FOLDER_INFO;

typedef struct _MEDIA_FILE_INFO_
{
    UBYTE *name;
    ULONG type;
    ULONG fileType;
}MEDIA_FILE_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_CONTENT_QUERY* JNI_CONTENT_QUERY_REF;
    typedef JNI_FOLDER_INFO* JNI_FOLDER_INFO_REF;
    typedef JNI_MEDIA_FILE_INFO* JNI_MEDIA_FILE_INFO_REF;
    typedef JNI_CONTENT_LIST_INFO* JNI_CONTENT_LIST_INFO_REF;
#else
    typedef jobject JNI_CONTENT_QUERY_REF;
    typedef jobject JNI_FOLDER_INFO_REF;
    typedef jobject JNI_MEDIA_FILE_INFO_REF;
    typedef jobject JNI_CONTENT_LIST_INFO_REF;
#endif


#define NATDEVICECONTENT_natCreateDeviceContentList \
            Java_com_nds_core_pluggable_content_DeviceContentListImpl_natCreateDeviceContentList

#define NATDEVICECONTENT_natGetContentType \
            Java_com_nds_core_pluggable_content_DeviceContentListImpl_natGetContentType

#define NATDEVICECONTENT_natGetPath \
            Java_com_nds_core_pluggable_content_ContenImpl_natGetPath

#define NATDEVICECONTENT_natGetHttpURLPath \
            Java_com_nds_core_pluggable_content_MediaFileImpl_natGetHttpURLPath

#define NATDEVICECONTENT_natGetDeviceContentFromIndex \
            Java_com_nds_core_pluggable_content_DeviceContentListImpl_natGetDeviceContentFromIndex

#define NATDEVICECONTENT_natdestroyDeviceContentList \
            Java_com_nds_core_pluggable_content_DeviceContentListImpl_natdestroyDeviceContentList

#endif /*_NAT_DEVICE_CONTENT_H_*/

#endif /* FEATURE_USB_MEDIAPLAYBACK_SUPPORT */

