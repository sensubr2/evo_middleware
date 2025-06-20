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
*  Task/Module Name    :  Native part of Folder Module                        *
*  File Name           :  natfolder.h                                         *
*  Author              :  Asha Thampi                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Folder                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:     $$Date:   Sept 13 2012 13:08:10  $         *
*                                                                             *
******************************************************************************/
#ifndef _NAT_FOLDER_H_
#define _NAT_FOLDER_H_


typedef struct
    _JNI_FOLDER_CONTENT_INFO
    {
        jobject property;
        jobject locator;
        jint tagId;
    }JNI_FOLDER_CONTENT_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_FOLDER_CONTENT_INFO* JNI_FOLDER_CONTENT_REF;
#else
typedef jobject JNI_FOLDER_CONTENT_REF;
#endif



typedef struct
    _JNI_FOLDER_PROPERTY_INFO
    {
        jobject autoGroup;
        jstring name;
        jint creationTime;
        jboolean lockEnabled;
        jint propertyMask;
    }JNI_FOLDER_PROPERTY_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_FOLDER_PROPERTY_INFO* JNI_FOLDER_PROPERTY_REF;
#else
typedef jobject JNI_FOLDER_PROPERTY_REF;
#endif

typedef struct
    _JNI_FOLDER_FILTER_PROPERTIES
    {
        jobject sortCriteria; 
        jint filterType;
        jint sortType;
        jint sortOrder;

    }JNI_FOLDER_FILTER_PROPERTIES;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_FOLDER_FILTER_PROPERTIES* JNI_FOLDER_FILTER_REF;
#else
typedef jobject JNI_FOLDER_FILTER_REF;
#endif

typedef struct
    _JNI_FOLDER_SORT_PROPERTIES
    {
        jint sortType;
        jint sortOrder;
    }JNI_FOLDER_SORT_PROPERTIES;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_FOLDER_SORT_PROPERTIES* JNI_FOLDER_SORT_REF;
#else
typedef jobject JNI_FOLDER_SORT_REF;
#endif

#define NATCONTENT_natCreateContentCollection   \
        Java_com_nds_core_epg_content_management_ContentCollectionFactoryImpl_natCreateContentCollection

#define NATCONTENT_natUpdateFolderProperty      \
        Java_com_nds_core_epg_content_management_FolderImpl_natUpdateFolderProperty
        
#define NATCONTENT_natGetSize                   \
        Java_com_nds_core_epg_content_management_FolderImpl_natGetSize

#define NATCONTENT_natAddEventToFolder          \
        Java_com_nds_core_epg_content_management_FolderImpl_natAddEventToFolder
        
#define NATCONTENT_natIsEventPresent            \
        Java_com_nds_core_epg_content_management_FolderImpl_natIsEventPresent

#define NATCONTENT_natRemoveEventFromFolder     \
        Java_com_nds_core_epg_content_management_FolderImpl_natRemoveEventFromFolder

#define NATCONTENT_natRemoveAllEventsInFolder   \
        Java_com_nds_core_epg_content_management_FolderImpl_natRemoveAllEventsInFolder

#define NATCONTENT_natGetFolderListSize         \
        Java_com_nds_core_epg_content_management_FolderListIteratorImpl_natGetFolderListSize
        
#define NATCONTENT_natGetFolderPropertiesAtIndex \
        Java_com_nds_core_epg_content_management_FolderListIteratorImpl_natGetFolderPropertiesAtIndex

#define NATCONTENT_natGetEventLocatorAtIndex     \
        Java_com_nds_core_epg_content_management_FolderContentListIteratorImpl_natGetEventLocatorAtIndex

#endif        
