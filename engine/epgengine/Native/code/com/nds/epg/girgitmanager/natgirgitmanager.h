/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of UpdateManager Module                 *
*  File Name           :  natupdate.h                                         *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with UpdateManager                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_GIRGITMANAGER_H_
#define _NAT_GIRGITMANAGER_H_

typedef struct _JNI_GIRGIT_UPDATE_INFO
{
    jobject     sLoader;
    jint        girgitAction;
    jint        updateMode;
}JNI_GIRGIT_UPDATE_INFO;

typedef struct _JNI_SKIN_LOADER
{
    jint        type;
    jint        loaderHandle;
    jboolean    tunerRequired;
    jobject     skinLoaderStatusHandler;
}JNI_SKIN_LOADER;

typedef struct _JNI_THEME_CATALOG_LOADER
{
    jint        type;
    jint        loaderHandle;
    jboolean    tunerRequired;
    jobject     themeCatalogLoaderStatusHandler;
}JNI_THEME_CATALOG_LOADER;

typedef struct _JNI_LANGUAGEPACK_CATALOG_LOADER
{
    jint        type;
    jint        loaderHandle;
    jboolean    tunerRequired;
    jobject     languagepackCatalogLoaderStatusHandler;
}JNI_LANGUAGEPACK_CATALOG_LOADER;

typedef struct _JNI_HOUSEKEEPING_LOADER
{
    jint        type;
    jint        loaderHandle;
    jboolean    tunerRequired;
    jobject     houseKeepingLoaderStatusHandler;
    jobject     activity;
}JNI_HOUSEKEEPING_LOADER;

typedef struct
_JNI_HOUSEKEEPING_ACTIVITY
{
    jstring     language;
    jint        activity;
    jint        resolution;
    jint        imageMirrorType;
}JNI_HOUSEKEEPING_ACTIVITY;

typedef struct
    _JNI_GiM_THEME_INFO
{
    jobject     sLoader;
    jstring     themeName;
    jstring     previewFileName;
    jint        isBase;
    jint        isActive;
}JNI_GiM_THEME_INFO;

typedef struct
    _JNI_GiM_LANGUAGEPACK_INFO
{
    jobject     sLoader;
    jstring     languagePackName;
    jstring     languageCode;
    jint        imageMirrorType;
    jint        isActive;
}JNI_GiM_LANGUAGEPACK_INFO;

/* Structrue for storage device status entry */
typedef struct
    _LOADER_STATUS_LIST_ENTRY
{
    jobject     handler;        /* The Java listener object ID */
	NAT_METHOD	methp;
    ULONG       loaderHandle;   /* loader Handle - fill at the time of listener registeration */
    struct LOADER_STATUS_LIST_ENTRY     *next;
}LOADER_STATUS_LIST_ENTRY;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_GIRGIT_UPDATE_INFO* JNI_GIRGIT_UPDATE_INFO_OBJREF;
    typedef JNI_SKIN_LOADER* JNI_SKIN_LOADER_OBJREF;
    typedef JNI_THEME_CATALOG_LOADER* JNI_THEME_CATALOG_LOADER_OBJREF;
    typedef JNI_HOUSEKEEPING_LOADER* JNI_HOUSEKEEPING_LOADER_OBJREF;
    typedef JNI_HOUSEKEEPING_ACTIVITY* JNI_HOUSEKEEPING_ACTIVITY_OBJREF;
    typedef JNI_GiM_THEME_INFO* JNI_GiM_THEME_INFO_OBJREF;
    typedef JNI_LANGUAGEPACK_CATALOG_LOADER* JNI_LANGUAGEPACK_CATALOG_LOADER_OBJREF;
    typedef JNI_GiM_LANGUAGEPACK_INFO* JNI_GiM_LANGUAGEPACK_INFO_OBJREF;
#else
    typedef jobject JNI_GIRGIT_UPDATE_INFO_OBJREF;
    typedef jobject JNI_SKIN_LOADER_OBJREF;
    typedef jobject JNI_THEME_CATALOG_LOADER_OBJREF;
    typedef jobject JNI_HOUSEKEEPING_LOADER_OBJREF;
    typedef jobject JNI_HOUSEKEEPING_ACTIVITY_OBJREF;
    typedef jobject JNI_GiM_THEME_INFO_OBJREF;
    typedef jobject JNI_LANGUAGEPACK_CATALOG_LOADER_OBJREF;
    typedef jobject JNI_GiM_LANGUAGEPACK_INFO_OBJREF;
#endif

#define NATGIRGIT_natSetGirgitResourcePoolStatusCallback  \
    Java_com_nds_core_epg_girgitmanager_UpdateManagerImpl_natSetGirgitResourcePoolStatusCallback

#define NATGIRGIT_natSetGirgitUpdateCallback    \
    Java_com_nds_core_epg_girgitmanager_UpdateManagerImpl_natSetGirgitUpdateCallback

#define NATGIRGIT_natRegisterSkinLoaderStatusListener   \
    Java_com_nds_core_epg_girgitmanager_SkinLoader_natRegisterSkinLoaderStatusListener

#define NATGIRGIT_natDeregisterSkinLoaderStatusListener \
    Java_com_nds_core_epg_girgitmanager_SkinLoader_natDeregisterSkinLoaderStatusListener

#define NATGIRGIT_natRegisterThemeCatalogLoaderStatusListener   \
    Java_com_nds_core_epg_girgitmanager_ThemeCatalogLoader_natRegisterThemeCatalogLoaderStatusListener

#define NATGIRGIT_natDeregisterThemeCatalogLoaderStatusListener \
    Java_com_nds_core_epg_girgitmanager_ThemeCatalogLoader_natDeregisterThemeCatalogLoaderStatusListener

#define NATGIRGIT_natRegisterHouseKeepingLoaderStatusListener   \
    Java_com_nds_core_epg_girgitmanager_HouseKeepingLoader_natRegisterHouseKeepingLoaderStatusListener

#define NATGIRGIT_natDeregisterHouseKeepingLoaderStatusListener \
    Java_com_nds_core_epg_girgitmanager_HouseKeepingLoader_natDeregisterHouseKeepingLoaderStatusListener

#define NATGIRGIT_natGetGirgitResourcePool  \
    Java_com_nds_core_epg_girgitmanager_UpdateManagerImpl_natGetGirgitResourcePool

#define NATGIRGIT_natGetUpdateInfo  \
    Java_com_nds_core_epg_girgitmanager_UpdateInfo_natGetUpdateInfo

#define NATGIRGIT_natSetUpdateMode  \
    Java_com_nds_core_epg_girgitmanager_UpdateInfo_natSetUpdateMode

#define NATGIRGIT_natLoad   \
    Java_com_nds_core_epg_girgitmanager_GirgitLoader_natLoad

#define NATGIRGIT_natUnLoad \
    Java_com_nds_core_epg_girgitmanager_GirgitLoader_natUnLoad

#define NATGIRGIT_natCreateHandle   \
    Java_com_nds_core_epg_girgitmanager_GirgitLoader_natCreateHandle

#define NATGIRGIT_natGetODUSkinLoader   \
    Java_com_nds_core_epg_girgitmanager_SkinLoader_natGetODUSkinLoader

#define NATGIRGIT_natIsTunerRequiredForThemeCatalogFetch  \
    Java_com_nds_core_epg_girgitmanager_ThemeCatalogLoader_natIsTunerRequiredForThemeCatalogFetch

#define NATGIRGIT_natLoadThemeCatalog  \
    Java_com_nds_core_epg_girgitmanager_ThemeCatalogLoader_natLoadThemeCatalog

#define NATGIRGIT_natUnloadThemeCatalog  \
    Java_com_nds_core_epg_girgitmanager_ThemeCatalogLoader_natUnloadThemeCatalog

#define NATGIRGIT_natGetThemeCatalog  \
    Java_com_nds_core_epg_girgitmanager_ThemeCatalog_natGetThemeCatalog

#define NATGIRGIT_natHandleHouseKeepingActivity   \
    Java_com_nds_core_epg_girgitmanager_HouseKeepingLoader_natHandleHouseKeepingActivity

#define NATGIRGIT_natIsTunerRequiredForActivity   \
    Java_com_nds_core_epg_girgitmanager_HouseKeepingLoader_natIsTunerRequiredForActivity

#define NATGIRGIT_natSkinLoaderFinalizer   \
    Java_com_nds_core_epg_girgitmanager_SkinLoader_natSkinLoaderFinalizer

#define NATGIRGIT_natThemeCatalogLoaderFinalizer   \
        Java_com_nds_core_epg_girgitmanager_ThemeCatalogLoader_natThemeCatalogLoaderFinalizer

#define NATGIRGIT_natRegisterLanguagePackCatalogLoaderStatusListener   \
    Java_com_nds_core_epg_girgitmanager_LanguagePackCatalogLoader_natRegisterLanguagePackCatalogLoaderStatusListener

#define NATGIRGIT_natDeregisterLanguagePackCatalogLoaderStatusListener \
    Java_com_nds_core_epg_girgitmanager_LanguagePackCatalogLoader_natDeregisterLanguagePackCatalogLoaderStatusListener

    #define NATGIRGIT_natIsTunerRequiredForLanguagePackCatalogFetch  \
    Java_com_nds_core_epg_girgitmanager_LanguagePackCatalogLoader_natIsTunerRequiredForLanguagePackCatalogFetch

#define NATGIRGIT_natLoadLanguagePackCatalog  \
    Java_com_nds_core_epg_girgitmanager_LanguagePackCatalogLoader_natLoadLanguagePackCatalog

#define NATGIRGIT_natUnloadLanguagePackCatalog  \
    Java_com_nds_core_epg_girgitmanager_LanguagePackCatalogLoader_natUnloadLanguagePackCatalog

#define NATGIRGIT_natGetLanguagePackCatalog  \
    Java_com_nds_core_epg_girgitmanager_LanguagePackCatalog_natGetLanguagePackCatalog

#define NATGIRGIT_natLanguagePackCatalogLoaderFinalizer   \
        Java_com_nds_core_epg_girgitmanager_LanguagePackCatalogLoader_natLanguagePackCatalogLoaderFinalizer

#endif /* _NAT_GIRGITMANAGER_H_ */


