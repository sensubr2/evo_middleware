/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name             :  VMEngine                                       *
*  Task/Module Name         :                                                 *
*  File Name                :                                                 *
*  Author                   :  Sujay B                                        *
*  Originated               :                                                 *
*                                                                             *
*  Description              :                                                 *
*******************************************************************************/

#ifndef _NAT_RESOURCEPOOL_H_
#define _NAT_RESOURCEPOOL_H_

#if 0
#define NATRESOURCEPOOL_natResourceCount                \
Java_com_nds_core_epg_resourcepool_ResourcePool_natResourceCount
#endif

#define NATRESOURCEPOOL_natRegisterResourcePoolUpdateListener \
Java_com_nds_core_epg_resourcepool_ResourcePool_natRegisterResourcePoolUpdateListener

#define NATRESOURCEPOOL_natDeregisterResourcePoolUpdateListener   \
Java_com_nds_core_epg_resourcepool_ResourcePool_natDeregisterResourcePoolUpdateListener

#define NATRESOURCEPOOL_natGetGirgitURLSchemaResourceData       \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitURLSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitFontSchemaResourceData    \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitFontSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitColorSchemaResourceData \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitColorSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitStringSchemaResourceData    \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitStringSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitImageSchemaResourceData \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitImageSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitScreenSchemaResourceData    \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitScreenSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitAnimationMapSchemaResourceData  \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitAnimationMapSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitAnimationSchemeSchemaResourceData   \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitAnimationSchemeSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitStyleSchemaResourceData \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitStyleSchemaResourceData

#define NATRESOURCEPOOL_natGetGirgitGroupSchemaResourceData \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitGroupSchemaResourceData

#define NATRESOURCEPOOL_natGetCustomSchemaResourceData  \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetCustomSchemaResourceData

#define NATRESOURCEPOOL_natGetResourceData  \
Java_com_nds_core_epg_resourcepool_Resource_natGetResourceData

#define NATRESOURCEPOOL_natGetPalette  \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetPalette

#define NATRESOURCEPOOL_natGetGirgitContextSchemaResourceData    \
Java_com_nds_core_epg_resourcepool_ResourcePool_natGetGirgitContextSchemaResourceData


#define MAX_NAT_RESOURCE_DATA_SIZE (0xFFFE)

/* Same as in ResourcePool.java */
typedef struct
{
    jobject     resourcePoolUpdateHandler;
    jint        resourcePoolID;
}JNI_RESOURCE_POOL;

/* Same as in ScreenResource.java */
typedef struct
{
    jint        resourceID;
    jint        resourcePoolID;
    jbyte  		resourcepoolSchemaID;
}JNI_CUSTOM_RESOURCE;

/* Same as in URLResource.java */
typedef struct
{
    jint        resourceID;
    jint        resourcePoolID;
    jbyte   	resourcepoolSchemaID;
    jstring 	url;
    jint        urlType;
}JNI_URL_RESOURCE;

/* Same as in FontResource.java */
typedef struct
{
    jint        resourceID;
    jint        resourcePoolID;
    jbyte   	resourcepoolSchemaID;
    jstring     fontFileName;
    jint        fontSize;
    jint       	ascent;
    jint       	descent;
}JNI_FONT_RESOURCE;

/* Same as in ColorResource.java */
typedef struct
{
    jint        resourceID;
    jint        resourcePoolID;
    jbyte   	resourcepoolSchemaID;
    jobject     color;
}JNI_COLOR_RESOURCE;

/* Same as in StringResource.java */
typedef struct
{
    jint        resourceID;
    jint        resourcePoolID;
    jbyte   	resourcepoolSchemaID;
    jstring     string;
    jstring     languageCode;
}JNI_STRING_RESOURCE;

/* Same as in ImageResource.java */
typedef struct
{
    jint        resourceID;
    jint        resourcePoolID;
    jbyte       resourcepoolSchemaID;
    jint        cachePriority;
    jint        imageType;
    jint        mirrorType;
    jint        palleteSource;	
}JNI_IMAGE_RESOURCE;

typedef struct
{
    jintArray palette;
    jint colorMode;
}JNI_COLOR_PALETTE;

/* Same as in ScreenResource.java */
#define JNI_SCREEN_RESOURCE_OBJREF JNI_CUSTOM_RESOURCE_OBJREF

/* Same as in AnimationMapResource.java */
#define JNI_ANIMATIONMAP_RESOURCE_OBJREF   JNI_CUSTOM_RESOURCE_OBJREF

/* Same as in AnimationSchemeResource.java */
#define JNI_ANIMATIONSCHEME_RESOURCE_OBJREF        JNI_CUSTOM_RESOURCE_OBJREF

/* Same as in StyleResource.java */
#define JNI_STYLE_RESOURCE_OBJREF  JNI_CUSTOM_RESOURCE_OBJREF

/* Same as in PopupConfigResource.java */
#define JNI_POPUPCONFIG_RESOURCE_OBJREF    JNI_CUSTOM_RESOURCE_OBJREF

/* Same as in GroupResource.java */
#define JNI_GROUP_RESOURCE_OBJREF     JNI_CUSTOM_RESOURCE_OBJREF

/* Same as in GroupResource.java */
#define JNI_CONTEXT_RESOURCE_OBJREF     JNI_CUSTOM_RESOURCE_OBJREF

typedef struct _JNI_COLOR
{
    jint r;
    jint g;
    jint b;
    jint a;
}JNI_COLOR;

/* Structrue for storage device status entry */
typedef struct
    _JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY
    {
        jobject     handler;        /* The Java listener object ID */
            
    	NAT_METHOD 	methp;			/* The method pointer of the Java listener */
        ULONG       schemaMask;     /* Resource Schema Mask*/
        struct _JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY       *next;
    }JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY;

/* Same as in ResourcePool.java */
typedef struct
_JNI_RESOURCE_POOL_LISTENER_LIST
{
    ULONG       resourcePoolID; /* Resource Pool ID */
    JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY*  resourcepool_listener_list_entry_head;
    struct _JNI_RESOURCE_POOL_LISTENER_LIST*        next;
}JNI_RESOURCE_POOL_LISTENER_LIST;

/* Same as in ResourcePool.java */
typedef struct
_JNI_RESOURCE_POOL_UPDATE_HANDLER
{
    jobject     resourcePoolUpdateListener;
    jobject     resourcePool;
    jint        resourceSchemaMask;
    jboolean    listenerRegistered;
}JNI_RESOURCE_POOL_UPDATE_HANDLER;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_RESOURCE_POOL* JNI_RESOURCE_POOL_OBJREF;
    typedef JNI_CUSTOM_RESOURCE* JNI_CUSTOM_RESOURCE_OBJREF;
    typedef JNI_URL_RESOURCE* JNI_URL_RESOURCE_OBJREF;
    typedef JNI_FONT_RESOURCE* JNI_FONT_RESOURCE_OBJREF;
    typedef JNI_COLOR_RESOURCE* JNI_COLOR_RESOURCE_OBJREF;
    typedef JNI_STRING_RESOURCE* JNI_STRING_RESOURCE_OBJREF;
    typedef JNI_IMAGE_RESOURCE* JNI_IMAGE_RESOURCE_OBJREF;
    typedef JNI_COLOR_PALETTE* JNI_COLOR_PALETTE_OBJREF;
    typedef JNI_COLOR* JNI_COLOR_OBJREF;    
    typedef JNI_RESOURCE_POOL_UPDATE_HANDLER* JNI_RESOURCE_POOL_UPDATE_HANDLER_OBJREF;      
#else
    typedef jobject JNI_RESOURCE_POOL_OBJREF;
    typedef jobject JNI_CUSTOM_RESOURCE_OBJREF;
    typedef jobject JNI_URL_RESOURCE_OBJREF;
    typedef jobject JNI_FONT_RESOURCE_OBJREF;
    typedef jobject JNI_COLOR_RESOURCE_OBJREF;
    typedef jobject JNI_STRING_RESOURCE_OBJREF;
    typedef jobject JNI_IMAGE_RESOURCE_OBJREF;
    typedef jobject JNI_COLOR_PALETTE_OBJREF;
    typedef jobject JNI_COLOR_OBJREF;
    typedef jobject JNI_RESOURCE_POOL_UPDATE_HANDLER_OBJREF;    
#endif

#endif /* _NAT_RESOURCEPOOL_H_ */


