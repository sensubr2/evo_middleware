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
*  Task/Module Name    :  Native part of UpdateManager Module                 *
*  File Name           :  natupdate.c                                         *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  JNI module to deal with UpdateManager               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <time.h>
#include <string.h>
#include "type.h"
#include "apitype.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "natgirgitmanager.h"
#include "natresourcepool.h"
#include "natutil.h"
#include "jni.h"

#include "gimtypes.h"
#include "resourcepool.h"
#include "gimapi.h"
#include "gimutil.h"
#include "gimadapter.h"


#define GiM_LOADER_SKIN 0
#define GiM_PROJECT_ODU 4
#define GiM_LOADER_STATE_SUCCESS 0x40

/**************************
*   event callback members    *
***************************/
static  jobject      girgitResourcePoolStatusCallbackObj        = 0;
static  NAT_METHOD    ptrGirgitResourcePoolStatusCallbackMeth    = NULLVAL;

static  jobject      girgitUpdateCallbackObj        = 0;
static  NAT_METHOD    ptrGirgitUpdateCallbackMeth    = NULLVAL;

static NatEnv *gEnv = NULL;
/******************
*                  *
******************/
static LOADER_STATUS_LIST_ENTRY *f_skin_loader_status_list_head = NULL;

static LOADER_STATUS_LIST_ENTRY *f_theme_catalog_loader_status_list_head = NULL;

static LOADER_STATUS_LIST_ENTRY *f_housekeeping_loader_status_list_head = NULL;

static LOADER_STATUS_LIST_ENTRY *f_languagepack_catalog_loader_status_list_head = NULL;
/******************
*                  *
******************/
static void girgitNativeSkinLoaderFinalizer(void *env, jobject jSkinLoader);

static void girgitNativeThemeCatalogLoaderFinalizer(void *env, jobject jThemeCatalogLoader);

static void girgitNativeLanguagePackCatalogLoaderFinalizer(void *env, jobject jLanguagePackCatalogLoader);

static LOADER_STATUS_LIST_ENTRY *GetLoaderStatusListEntry(_in_ LOADER_STATUS_LIST_ENTRY *loader_status_list_node,_in_ ULONG loader_handle);

static void NotifyJava_GirgitResourcePoolStatus(_in_ int resourcePoolStatus);

static void NotifyJava_GirgitUpdate(_in_ ULONG updateHandle);

static void NotifyJava_SkinLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status);

static void NotifyJava_ThemeCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfThemes);

static void NotifyJava_LanguagePackCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks);

static void NotifyJava_HouseKeepingLoaderStatus(_in_ ULONG loader_handle,_in_ int status);

static jint SerialiseGirgitResourcePool(NatEnv* env,RESOURCE_POOL_HANDLE respool_handle,jobject jResourcePool);

static jint SerialiseGirgitUpdateInfo(void* env,GIRGIT_LOADER* gim_loader,jobject jUpdateInfo);

static jint SerialiseSkinLoader(void* env,GIRGIT_LOADER* gim_loader,jobject jSkinLoader);

static void convertStatus(NatEnv* env,GiM_STATUS status,jobject jObjStatus);

static jint populateThemeCatalogObjArray(NatEnv *env, jobjectArray jObjArrayThemetList,
                                        jint jStartIdx, jint jNumThemes,GIRGIT_THEME_CATALOG* theme_catalog);

static jint DeserialiseHouseKeepingActivity(NatEnv* env, jobject jHouseKeppingActivity, HOUSEKEEPING_ACTIVITY* housekeeping_activity);

static jint populateLanguagePackCatalogObjArray(NatEnv *env, jobjectArray jObjArrayLanguagePackList,
        			jint jStartIdx, jint jNumLanguagePacks,GIRGIT_LANGUAGEPACK_CATALOG* languagepack_catalog);

NATEXPORT void NATCALL NATGIRGIT_natSetGirgitResourcePoolStatusCallback(NatEnv *env, jclass thisClass,jobject jGirgitResourcePoolStatusHandlerObj)
{
#ifndef FEATURE_STANDARD_JNI
    int meth_index = 0;
#endif
    NAT_CLASSREF clsp = NULLVAL;

    if ((env == NULL) || (jGirgitResourcePoolStatusHandlerObj == 0))
    {
        GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NULL);

        if (girgitResourcePoolStatusCallbackObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, girgitResourcePoolStatusCallbackObj);
            girgitResourcePoolStatusCallbackObj  = 0;
        }
        ptrGirgitResourcePoolStatusCallbackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jGirgitResourcePoolStatusHandlerObj);
        if(clsp != NULLVAL)
        {
            girgitResourcePoolStatusCallbackObj     = jGirgitResourcePoolStatusHandlerObj;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            ptrGirgitResourcePoolStatusCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "girgitRPStatusEvent", "(B)V");
            girgitResourcePoolStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, girgitResourcePoolStatusCallbackObj);
            gEnv = env;
            GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(NotifyJava_GirgitResourcePoolStatus);
        }
    }

}

NATEXPORT void NATCALL NATGIRGIT_natSetGirgitUpdateCallback(NatEnv *env, jclass thisClass,jobject jGirgitUpdateHandlerObj)
{
#ifndef FEATURE_STANDARD_JNI
    int meth_index = 0;
#endif
    NAT_CLASSREF clsp = NULLVAL;

    if ((env == NULL) || (jGirgitUpdateHandlerObj == 0))
    {
        GiMAPIGirgitManagerRegisterGirgitUpdateHandler(NULL);

        if (girgitUpdateCallbackObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, girgitUpdateCallbackObj);
            girgitUpdateCallbackObj  = 0;
        }
        ptrGirgitUpdateCallbackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jGirgitUpdateHandlerObj);
        if(clsp != NULLVAL)
        {
            girgitUpdateCallbackObj     = jGirgitUpdateHandlerObj;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            ptrGirgitUpdateCallbackMeth = NAT_GET_METHOD(env,clsp, meth_index, "girgitUpdateEvent", "(I)V");
            girgitUpdateCallbackObj = NAT_SET_PERSIST_OBJECT (env, girgitUpdateCallbackObj);
            gEnv = env;
            GiMAPIGirgitManagerRegisterGirgitUpdateHandler(NotifyJava_GirgitUpdate);
        }
    }
}

NATEXPORT void NATCALL NATGIRGIT_natRegisterSkinLoaderStatusListener(NatEnv *env, jobject jSkinLoader,jobject jSkinLoaderStatusHandler)
{
#ifndef FEATURE_STANDARD_JNI
    int meth_index = 0;
#endif
    NAT_CLASSREF clsp = NULLVAL;
    JNI_SKIN_LOADER_OBJREF jni_skin_loader = NULLVAL;
    LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

    /* Add this listener to our list */
    loader_status_list_entry = (LOADER_STATUS_LIST_ENTRY*)PDalloc(sizeof (LOADER_STATUS_LIST_ENTRY));

    if((loader_status_list_entry != NULL)  &&(env != NULL))
    {
        clsp = NAT_GET_OBJCLASSREF(env, jSkinLoaderStatusHandler);
        if(clsp != NULLVAL)
        {
            loader_status_list_entry->handler       = jSkinLoaderStatusHandler;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            loader_status_list_entry->methp = NAT_GET_METHOD(env,clsp, meth_index, "loaderStatusEvent", "(II)V");
            jni_skin_loader                         = (JNI_SKIN_LOADER_OBJREF)NAT_GET_OBJREF(env, jSkinLoader);
			if(jni_skin_loader != NULLVAL)
			{
            	loader_status_list_entry->loaderHandle  =NAT_GET_INT(env, jni_skin_loader,loaderHandle);
			}
			if(f_skin_loader_status_list_head == NULL)
            {
                /* 1st element in list */
                loader_status_list_entry->next = NULL;
                gEnv = env;
                /* Register the listener only once with GiM */
                GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(NotifyJava_SkinLoaderStatus);
            }
            else
            {
                /* link into existing list */
                loader_status_list_entry->next = (struct LOADER_STATUS_LIST_ENTRY*)f_skin_loader_status_list_head;
            }
            f_skin_loader_status_list_head = loader_status_list_entry;
        }
    }
    else
    {
        /* TODO : out of memory */
    }
}

NATEXPORT void NATCALL NATGIRGIT_natDeregisterSkinLoaderStatusListener(NatEnv *env, jclass thisClass,jobject jSkinLoaderStatusHandler)
{
    LOADER_STATUS_LIST_ENTRY *loader_status_list_node       = f_skin_loader_status_list_head;
    LOADER_STATUS_LIST_ENTRY *prev_loader_status_list_node  = NULL;

    /* Remove this listener from our list */
    while (loader_status_list_node != NULL)
    {
        if (loader_status_list_node->handler == jSkinLoaderStatusHandler)
        {
            if (loader_status_list_node == f_skin_loader_status_list_head)
            {
                /* reset the list of the head */
                f_skin_loader_status_list_head = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
            }
            else
            {
                /* re-link the list around this node that will be removed */
                prev_loader_status_list_node->next = loader_status_list_node->next;
            }
            PDfree(loader_status_list_node);
            break;  /* from while */
        }
        prev_loader_status_list_node = loader_status_list_node;
        loader_status_list_node = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
    }

    if (f_skin_loader_status_list_head == NULL)
    {
        /* DeRegister the listener with appengine */
        GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(NULL);
    }
}

NATEXPORT void NATCALL NATGIRGIT_natRegisterThemeCatalogLoaderStatusListener(NatEnv *env, jobject jThemeCatalogLoader,jobject jThemeCatalogLoaderStatusHandler)
{
#ifndef FEATURE_STANDARD_JNI
    int meth_index = 0;
#endif
    NAT_CLASSREF clsp = NULLVAL;
    JNI_THEME_CATALOG_LOADER_OBJREF jni_theme_catalog_loader = NULLVAL;
    LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

    /* Add this listener to our list */
    loader_status_list_entry = (LOADER_STATUS_LIST_ENTRY*)PDalloc(sizeof (LOADER_STATUS_LIST_ENTRY));

    if((loader_status_list_entry != NULL)  &&(env != NULL))
    {
        clsp = NAT_GET_OBJCLASSREF(env, jThemeCatalogLoaderStatusHandler);
        if(clsp != NULLVAL)
        {
            loader_status_list_entry->handler       = jThemeCatalogLoaderStatusHandler;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            loader_status_list_entry->methp         = NAT_GET_METHOD(env,clsp, meth_index, "loaderStatusEvent", "(III)V");
            jni_theme_catalog_loader                = (JNI_THEME_CATALOG_LOADER_OBJREF)NAT_GET_OBJREF(env, jThemeCatalogLoader);
			if(jni_theme_catalog_loader != NULLVAL)
			{
            	loader_status_list_entry->loaderHandle  = NAT_GET_INT(env,jni_theme_catalog_loader,loaderHandle);
			}
            if(f_theme_catalog_loader_status_list_head == NULL)
            {
                /* 1st element in list */
                loader_status_list_entry->next = NULL;
                /* Register the listener only once with GiM */
                gEnv = env;
                GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(NotifyJava_ThemeCatalogLoaderStatus);
#ifndef FEATURE_STANDARD_JNI
                uChaiSetFinalizeCallback(env, jThemeCatalogLoader, girgitNativeThemeCatalogLoaderFinalizer);
#endif
            }
            else
            {
                /* link into existing list */
                loader_status_list_entry->next = (struct LOADER_STATUS_LIST_ENTRY*)f_theme_catalog_loader_status_list_head;
            }
            f_theme_catalog_loader_status_list_head = loader_status_list_entry;
        }
    }
    else
    {
        /* TODO : out of memory */
    }
}

NATEXPORT void NATCALL NATGIRGIT_natDeregisterThemeCatalogLoaderStatusListener(NatEnv *env, jclass thisClass,jobject jThemeCatalogLoaderStatusHandler)
{
    LOADER_STATUS_LIST_ENTRY *loader_status_list_node       = f_theme_catalog_loader_status_list_head;
    LOADER_STATUS_LIST_ENTRY *prev_loader_status_list_node  = NULL;

    /* Remove this listener from our list */
    while (loader_status_list_node != NULL)
    {
        if (loader_status_list_node->handler == jThemeCatalogLoaderStatusHandler)
        {
            if (loader_status_list_node == f_theme_catalog_loader_status_list_head)
            {
                /* reset the list of the head */
                f_theme_catalog_loader_status_list_head = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
            }
            else
            {
                /* re-link the list around this node that will be removed */
                prev_loader_status_list_node->next = loader_status_list_node->next;
            }
            PDfree(loader_status_list_node);
            break;  /* from while */
        }
        prev_loader_status_list_node = loader_status_list_node;
        loader_status_list_node = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
    }

    if (f_theme_catalog_loader_status_list_head == NULL)
    {
        /* DeRegister the listener with appengine */
        GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(NULL);
    }
}

NATEXPORT void NATCALL NATGIRGIT_natRegisterHouseKeepingLoaderStatusListener(NatEnv *env, jobject jHouseKeepingLoader,jobject jHouseKeepingLoaderStatusHandler)
{
#ifndef FEATURE_STANDARD_JNI
    int meth_index = 0;
#endif
    NAT_CLASSREF clsp = NULLVAL;
    JNI_HOUSEKEEPING_LOADER_OBJREF jni_housekeeping_loader = NULLVAL;
    LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

    /* Add this listener to our list */
    loader_status_list_entry = (LOADER_STATUS_LIST_ENTRY*)PDalloc(sizeof (LOADER_STATUS_LIST_ENTRY));

    if((loader_status_list_entry != NULL)  &&(env != NULL))
    {
        clsp                                    = NAT_GET_OBJCLASSREF(env, jHouseKeepingLoaderStatusHandler);
        if(clsp != NULLVAL)
        {
            loader_status_list_entry->handler       = jHouseKeepingLoaderStatusHandler;
			#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
			#endif
            loader_status_list_entry->methp         = NAT_GET_METHOD(env,clsp, meth_index, "loaderStatusEvent", "(I)V");
            jni_housekeeping_loader                 = (JNI_HOUSEKEEPING_LOADER_OBJREF)NAT_GET_OBJREF(env, jHouseKeepingLoader);
			if(jni_housekeeping_loader != NULLVAL )
			{
		    	loader_status_list_entry->loaderHandle  = NAT_GET_INT(env,jni_housekeeping_loader,loaderHandle);
			}
            if(f_housekeeping_loader_status_list_head == NULL)
            {
                /* 1st element in list */
                loader_status_list_entry->next = NULL;
                gEnv = env;
                /* Register the listener only once with GiM */
                GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler(NotifyJava_HouseKeepingLoaderStatus);
            }
            else
            {
                /* link into existing list */
                loader_status_list_entry->next = (struct LOADER_STATUS_LIST_ENTRY*)f_housekeeping_loader_status_list_head;
            }
            f_housekeeping_loader_status_list_head = loader_status_list_entry;
        }
    }
    else
    {
        /* TODO : out of memory */
    }

}

NATEXPORT void NATCALL NATGIRGIT_natDeregisterHouseKeepingLoaderStatusListener(NatEnv *env, jclass thisClass,jobject jHouseKeepingLoaderStatusHandler)
{
    LOADER_STATUS_LIST_ENTRY *loader_status_list_node       = f_housekeeping_loader_status_list_head;
    LOADER_STATUS_LIST_ENTRY *prev_loader_status_list_node  = NULL;

    /* Remove this listener from our list */
    while (loader_status_list_node != NULL)
    {
        if (loader_status_list_node->handler == jHouseKeepingLoaderStatusHandler)
        {
            if (loader_status_list_node == f_housekeeping_loader_status_list_head)
            {
                /* reset the list of the head */
                f_housekeeping_loader_status_list_head = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
            }
            else
            {
                /* re-link the list around this node that will be removed */
                prev_loader_status_list_node->next = loader_status_list_node->next;
            }
            PDfree(loader_status_list_node);
            break;  /* from while */
        }
        prev_loader_status_list_node = loader_status_list_node;
        loader_status_list_node = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
    }

    if (f_housekeeping_loader_status_list_head == NULL)
    {
        /* DeRegister the listener with appengine */
        GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler(NULL);
    }
}

NATEXPORT void NATCALL NATGIRGIT_natRegisterLanguagePackCatalogLoaderStatusListener(NatEnv *env, jobject jLanguagePackCatalogLoader,jobject jLanguagePackCatalogLoaderStatusHandler)
{
#ifndef FEATURE_STANDARD_JNI
    int meth_index = 0;
#endif
    NAT_CLASSREF clsp = NULLVAL;
    JNI_LANGUAGEPACK_CATALOG_LOADER_OBJREF jni_languagepack_catalog_loader = NULLVAL;
    LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

    /* Add this listener to our list */
    loader_status_list_entry = (LOADER_STATUS_LIST_ENTRY*)PDalloc(sizeof (LOADER_STATUS_LIST_ENTRY));

    if((loader_status_list_entry != NULL)  &&(env != NULL))
    {
        clsp = NAT_GET_OBJCLASSREF(env, jLanguagePackCatalogLoaderStatusHandler);
        if(clsp != NULLVAL)
        {
            loader_status_list_entry->handler       = jLanguagePackCatalogLoaderStatusHandler;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            loader_status_list_entry->methp         = NAT_GET_METHOD(env,clsp, meth_index, "loaderStatusEvent", "(III)V");
            jni_languagepack_catalog_loader                = (JNI_LANGUAGEPACK_CATALOG_LOADER_OBJREF)NAT_GET_OBJREF(env, jLanguagePackCatalogLoader);
            if(jni_languagepack_catalog_loader != NULLVAL)
            {
                loader_status_list_entry->loaderHandle  = NAT_GET_INT(env,jni_languagepack_catalog_loader,loaderHandle);
            }
            if(f_languagepack_catalog_loader_status_list_head == NULL)
            {
                /* 1st element in list */
                loader_status_list_entry->next = NULL;
                /* Register the listener only once with GiM */
                gEnv = env;
                GiMAPIGirgitManagerRegisterLanguagePackCatalogLoaderStatusHandler(NotifyJava_LanguagePackCatalogLoaderStatus);
#ifndef FEATURE_STANDARD_JNI
                uChaiSetFinalizeCallback(env, jLanguagePackCatalogLoader, girgitNativeLanguagePackCatalogLoaderFinalizer);
#endif
            }
            else
            {
                /* link into existing list */
                loader_status_list_entry->next = (struct LOADER_STATUS_LIST_ENTRY*)f_languagepack_catalog_loader_status_list_head;
            }
            f_languagepack_catalog_loader_status_list_head = loader_status_list_entry;
        }
    }
    else
    {
        /* TODO : out of memory */
    }
}

NATEXPORT void NATCALL NATGIRGIT_natDeregisterLanguagePackCatalogLoaderStatusListener(NatEnv *env, jclass thisClass,jobject jLanguagePackCatalogLoaderStatusHandler)
{
    LOADER_STATUS_LIST_ENTRY *loader_status_list_node       = f_languagepack_catalog_loader_status_list_head;
    LOADER_STATUS_LIST_ENTRY *prev_loader_status_list_node  = NULL;

    /* Remove this listener from our list */
    while (loader_status_list_node != NULL)
    {
        if (loader_status_list_node->handler == jLanguagePackCatalogLoaderStatusHandler)
        {
            if (loader_status_list_node == f_languagepack_catalog_loader_status_list_head)
            {
                /* reset the list of the head */
                f_languagepack_catalog_loader_status_list_head = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
            }
            else
            {
                /* re-link the list around this node that will be removed */
                prev_loader_status_list_node->next = loader_status_list_node->next;
            }
            PDfree(loader_status_list_node);
            break;  /* from while */
        }
        prev_loader_status_list_node = loader_status_list_node;
        loader_status_list_node = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
    }

    if (f_languagepack_catalog_loader_status_list_head == NULL)
    {
        /* DeRegister the listener with appengine */
        GiMAPIGirgitManagerRegisterLanguagePackCatalogLoaderStatusHandler(NULL);
    }
}

NATEXPORT jint NATCALL NATGIRGIT_natGetGirgitResourcePool(NatEnv *env, jclass thisClass,jobject jResourcePool)
{
    jint        jRet    = JNI_ERROR;
    GiM_STATUS  status  = GiM_ERROR;

    RESOURCE_POOL_HANDLE respool_handle = INVALID_RESOURCE_POOL_HANDLE;

    status = GiMAPIGirgitManagerGetResourcePool(&respool_handle);

    if(status == GiM_OK)
    {
        jRet = SerialiseGirgitResourcePool(env, respool_handle, jResourcePool);
    }
    else if(status == GiM_FATAL)
    {
        jRet = JNI_PARAM_ERROR;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATGIRGIT_natGetUpdateInfo(NatEnv *env, jclass thisClass,jobject jUpdateInfo)
{
    jint                     jRet                       = JNI_ERROR;
    GiM_STATUS               status                     = GiM_ERROR;
    JNI_GIRGIT_UPDATE_INFO_OBJREF jni_girgit_update_info     = NULLVAL;
    JNI_SKIN_LOADER_OBJREF jni_skin_laoder            = NULLVAL;
    GIRGIT_LOADER            gim_loader                 = {0};

    jni_girgit_update_info = (JNI_GIRGIT_UPDATE_INFO_OBJREF)NAT_GET_OBJREF(env, jUpdateInfo);

    if(jni_girgit_update_info != NULLVAL)
    {
        jni_skin_laoder = (JNI_SKIN_LOADER_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env,jni_girgit_update_info,sLoader,"Lcom/nds/core/epg/girgitmanager/SkinLoader;"));

        if(jni_skin_laoder != NULLVAL)
        {
            status = GiMAPIGirgitManagerGetLoader(NAT_GET_INT(env,jni_skin_laoder,loaderHandle),&gim_loader);
        }
    }

    if(status == GiM_OK)
    {
        jRet = SerialiseGirgitUpdateInfo(env,&gim_loader,jUpdateInfo);
    }

    return jRet;


}

NATEXPORT jint NATCALL NATGIRGIT_natSetUpdateMode(NatEnv *env, jclass thisClass, jint updateMode, jobject jSkinLoader)
{
    jint                jRet                = JNI_ERROR;
    GiM_STATUS          status              = GiM_ERROR;
    JNI_SKIN_LOADER_OBJREF jni_skin_laoder    = NULLVAL;

    jni_skin_laoder = (JNI_SKIN_LOADER_OBJREF)NAT_GET_OBJREF(env, jSkinLoader);

    if(jni_skin_laoder != NULLVAL)
    {
        status = GiMAPIGirgitManagerChangeUpdateMode(NAT_GET_INT(env,jni_skin_laoder,loaderHandle), (UBYTE)updateMode);
    }

    if(status == GiM_OK)
    {
        jRet = JNI_OK;
    }

    return jRet;

}

NATEXPORT void NATCALL NATGIRGIT_natLoad(NatEnv *env, jclass thisClass,jint jLoaderID,jobject jObjStatus)
{
    GiM_STATUS  status  = GiM_ERROR;

    status = GiMAPIGirgitManagerLoadUpdate((ULONG)jLoaderID);

    convertStatus(env,status,jObjStatus);
}

NATEXPORT void NATCALL NATGIRGIT_natUnLoad(NatEnv *env, jclass thisClass,jint jLoaderID,jobject jObjStatus)
{
    GiM_STATUS  status  = GiM_ERROR;

    status = GiMAPIGirgitManagerUnLoadUpdate((ULONG)jLoaderID);

    convertStatus(env,status,jObjStatus);
}

NATEXPORT jint NATCALL NATGIRGIT_natGetODUSkinLoader(NatEnv *env, jclass thisClass,jobject jSkinLoader,jstring jUrlPath)
{
    jint            jRet                = JNI_ERROR;
    GiM_STATUS      status              = GiM_ERROR;
    GIRGIT_LOADER   gim_loader          = {0};
    UBYTE           url_path[GiM_MAX_URI_SIZE] = {0};

    if(jUrlPath != 0)
    {
        JavaStringToCUBYTEArray(env,jUrlPath,url_path,GiM_MAX_URI_SIZE);

        status = GiMAPIGirgitManagerCreateLoader(GiM_LOADER_SKIN,GiM_PROJECT_ODU,url_path,&gim_loader);

        if(GiM_OK == status)
        {
            jRet = SerialiseSkinLoader(env,&gim_loader,jSkinLoader);
        }
    }

    return jRet;

}

NATEXPORT jboolean NATCALL NATGIRGIT_natIsTunerRequiredForThemeCatalogFetch(NatEnv *env, jclass thisClass)
{
    BOOLEAN         is_tuner_required = FALSE;

    is_tuner_required = GiMAPIGirgitManagerIsTunerRequiredForThemeCatalogFetch();

    return is_tuner_required;
}

NATEXPORT void NATCALL NATGIRGIT_natLoadThemeCatalog(NatEnv *env, jclass thisClass,jint jLoaderHandle,jobject jObjStatus)
{
    GiM_STATUS  status  = GiM_ERROR;

    status = GiMAPIGirgitManagerLoadThemeCatalog((ULONG)jLoaderHandle);

    convertStatus(env,status,jObjStatus);
}

NATEXPORT void NATCALL NATGIRGIT_natUnloadThemeCatalog(NatEnv *env, jclass thisClass,jint jLoaderHandle,jobject jObjStatus)
{
    GiM_STATUS  status  = GiM_ERROR;

    status = GiMAPIGirgitManagerUnloadThemeCatalog((ULONG)jLoaderHandle);

    convertStatus(env,status,jObjStatus);
}


NATEXPORT jint NATCALL NATGIRGIT_natGetThemeCatalog(NatEnv *env, jclass thisClass,
                                                            jobjectArray jObjArrayThemetList, jint jStartIdx, jint jNumThemes)

{
    jint                    jRet            = JNI_ERROR;
    GiM_STATUS              status          = GiM_ERROR;
    GIRGIT_THEME_CATALOG    theme_catalog   = {0};

    theme_catalog.num_themes = (UBYTE)jNumThemes;
    status = GiM_Malloc((theme_catalog.num_themes * sizeof(GIRGIT_THEME)), (void**)&(theme_catalog.girgit_themes));
    if(status == GiM_OK)
    {
        status = GiMAPIGirgitManagerGetThemeCatalog(&theme_catalog);
        if(status == GiM_OK)
        {
            jRet = populateThemeCatalogObjArray(env, jObjArrayThemetList, jStartIdx, jNumThemes,&theme_catalog);
        }
        GiM_Free((void**)&(theme_catalog.girgit_themes));
    }

    return jRet;

}

NATEXPORT jboolean NATCALL NATGIRGIT_natIsTunerRequiredForLanguagePackCatalogFetch(NatEnv *env, jclass thisClass)
{
    BOOLEAN         is_tuner_required = FALSE;

    is_tuner_required = GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch();

    return is_tuner_required;
}

NATEXPORT void NATCALL NATGIRGIT_natLoadLanguagePackCatalog(NatEnv *env, jclass thisClass,jint jLoaderHandle,jobject jObjStatus)
{
    GiM_STATUS  status  = GiM_ERROR;

    status = GiMAPIGirgitManagerLoadLanguagePackCatalog((ULONG)jLoaderHandle);

    convertStatus(env,status,jObjStatus);
}

NATEXPORT void NATCALL NATGIRGIT_natUnloadLanguagePackCatalog(NatEnv *env, jclass thisClass,jint jLoaderHandle,jobject jObjStatus)
{
    GiM_STATUS  status  = GiM_ERROR;

    status = GiMAPIGirgitManagerUnloadLanguagePackCatalog((ULONG)jLoaderHandle);

    convertStatus(env,status,jObjStatus);
}


NATEXPORT jint NATCALL NATGIRGIT_natGetLanguagePackCatalog(NatEnv *env, jclass thisClass,
                                                            jobjectArray jObjArrayThemetList, jint jStartIdx, jint jNumLanguagePacks)

{
    jint                    jRet            = JNI_ERROR;
    GiM_STATUS              status          = GiM_ERROR;
    GIRGIT_LANGUAGEPACK_CATALOG    languagepack_catalog   = {0};

    languagepack_catalog.num_languagepacks = (UBYTE)jNumLanguagePacks;
    status = GiM_Malloc((languagepack_catalog.num_languagepacks * sizeof(GIRGIT_LANGUAGEPACK)), (void**)&(languagepack_catalog.girgit_languagepacks));
    if(status == GiM_OK)
    {
        status = GiMAPIGirgitManagerGetLanguagePackCatalog(&languagepack_catalog);
        if(status == GiM_OK)
        {
            jRet = populateLanguagePackCatalogObjArray(env, jObjArrayThemetList, jStartIdx, jNumLanguagePacks,&languagepack_catalog);
        }
        GiM_Free((void**)&(languagepack_catalog.girgit_languagepacks));
    }

    return jRet;

}

NATEXPORT void NATCALL NATGIRGIT_natHandleHouseKeepingActivity(NatEnv *env, jclass thisClass,jobject jHouseKeepingLoader,jobject jObjStatus)
{
    jint        jRet    = JNI_ERROR;
    GiM_STATUS  status  = GiM_ERROR;
    JNI_HOUSEKEEPING_LOADER_OBJREF jni_housekeeping_loader = NULLVAL;
    HOUSEKEEPING_ACTIVITY housekeeping_activity = {0};

    jni_housekeeping_loader = (JNI_HOUSEKEEPING_LOADER_OBJREF)NAT_GET_OBJREF(env, jHouseKeepingLoader);

    if(jni_housekeeping_loader != NULLVAL)
    {
        housekeeping_activity.activity_handle = (ULONG)NAT_GET_INT(env,jni_housekeeping_loader,loaderHandle);

        jRet = DeserialiseHouseKeepingActivity(env, NAT_GET_OBJECT(env,jni_housekeeping_loader,activity,"Lcom/nds/core/epg/girgitmanager/HouseKeepingActivity;"), &housekeeping_activity);

        if(jRet == JNI_OK)
        {
            status = GiMAPIGirgitManagerHandleHouseKeepingActivity(&housekeeping_activity);
        }
    }

    convertStatus(env,status,jObjStatus);
}

NATEXPORT jboolean NATCALL NATGIRGIT_natIsTunerRequiredForActivity(NatEnv *env, jclass thisClass, jobject jHouseKeepingActivity)
{
    jint        jRet    = JNI_ERROR;
    BOOLEAN isTunerRequired = JNI_FALSE;
    HOUSEKEEPING_ACTIVITY housekeeping_activity = {0};

    jRet = DeserialiseHouseKeepingActivity(env, jHouseKeepingActivity, &housekeeping_activity);

    if(jRet == JNI_OK)
    {
        isTunerRequired = GiMAPIGirgitManagerIsTunerRequiredForActivity(&housekeeping_activity);
    }

    return isTunerRequired;
}

NATEXPORT jint NATCALL NATGIRGIT_natCreateHandle(NatEnv *env, jclass thisClass)
{
    return GiMUtil_GenerateHandle();
}

NATEXPORT void NATCALL NATGIRGIT_natSkinLoaderFinalizer(NatEnv *env, jobject jSkinLoader)
{
    girgitNativeSkinLoaderFinalizer(env,jSkinLoader);
}

NATEXPORT void NATCALL NATGIRGIT_natThemeCatalogLoaderFinalizer(NatEnv *env, jobject jThemeCatalogLoader)
{
    girgitNativeThemeCatalogLoaderFinalizer(env,jThemeCatalogLoader);
}

NATEXPORT void NATCALL NATGIRGIT_natLanguagePackCatalogLoaderFinalizer(NatEnv *env, jobject jLanguagePackCatalogLoader)
{
    girgitNativeLanguagePackCatalogLoaderFinalizer(env,jLanguagePackCatalogLoader);
}

/**************************************************************************************************
*                       Static Methods                                                                  *
***************************************************************************************************/
static void
    girgitNativeSkinLoaderFinalizer(void *env, jobject jSkinLoader)
{
    JNI_SKIN_LOADER_OBJREF  jni_skin_laoder = NULLVAL;
    GIRGIT_LOADER       gim_loader      = {0};
	jint jLoaderHandle = GiM_INVALID_HANDLE;

    jni_skin_laoder = (JNI_SKIN_LOADER_OBJREF)NAT_GET_OBJREF(env, jSkinLoader);

    if(jni_skin_laoder != NULLVAL)
    {
    	jLoaderHandle = NAT_GET_INT(env,jni_skin_laoder,loaderHandle);
        if(GiMAPIGirgitManagerGetLoader(jLoaderHandle,&gim_loader) == GiM_OK)
        {
            if((gim_loader.loader_type == GiM_LOADER_SKIN) && (gim_loader.loader_state != GiM_LOADER_STATE_SUCCESS))
            {
                NATGIRGIT_natDeregisterSkinLoaderStatusListener(env,0, NAT_GET_OBJECT(env,jni_skin_laoder,skinLoaderStatusHandler,"Lcom/nds/core/epg/girgitmanager/SkinLoader$SkinLoaderStatusHandler"));
                GiMAPIGirgitManagerRemoveLoader(jLoaderHandle);
            }
        }
    }
}

static void
    girgitNativeThemeCatalogLoaderFinalizer(void *env, jobject jThemeCatalogLoader)
{
    JNI_THEME_CATALOG_LOADER_OBJREF jni_theme_catalog_loader = NULLVAL;
    jint jLoaderHandle = GiM_INVALID_HANDLE;

    jni_theme_catalog_loader = (JNI_THEME_CATALOG_LOADER_OBJREF)NAT_GET_OBJREF(env, jThemeCatalogLoader);

    if(jni_theme_catalog_loader != NULLVAL)
    {
        jLoaderHandle = NAT_GET_INT(env,jni_theme_catalog_loader,loaderHandle);
        if(jLoaderHandle != GiM_INVALID_HANDLE)
        {
            NATGIRGIT_natDeregisterThemeCatalogLoaderStatusListener(env,0,NAT_GET_OBJECT(env,jni_theme_catalog_loader,themeCatalogLoaderStatusHandler,"Lcom/nds/core/epg/girgitmanager/ThemeCatalogLoader$ThemeCatalogLoaderStatusHandler;"));
        }
    }
}

static void
    girgitNativeLanguagePackCatalogLoaderFinalizer(void *env, jobject jLanguagePackCatalogLoader)
{
    JNI_LANGUAGEPACK_CATALOG_LOADER_OBJREF jni_languagepack_catalog_loader = NULLVAL;
    jint jLoaderHandle = GiM_INVALID_HANDLE;

    jni_languagepack_catalog_loader = (JNI_LANGUAGEPACK_CATALOG_LOADER_OBJREF)NAT_GET_OBJREF(env, jLanguagePackCatalogLoader);

    if(jni_languagepack_catalog_loader != NULLVAL)
    {
        jLoaderHandle = NAT_GET_INT(env,jni_languagepack_catalog_loader,loaderHandle);
        if(jLoaderHandle != GiM_INVALID_HANDLE)
        {
            NATGIRGIT_natDeregisterLanguagePackCatalogLoaderStatusListener(env,0,NAT_GET_OBJECT(env,jni_languagepack_catalog_loader,languagepackCatalogLoaderStatusHandler,"Lcom/nds/core/epg/girgitmanager/LanguagePackCatalogLoader$LanguagePackCatalogLoaderStatusHandler;"));
        }
    }
}

static LOADER_STATUS_LIST_ENTRY *GetLoaderStatusListEntry(_in_ LOADER_STATUS_LIST_ENTRY *loader_status_list_node,_in_ ULONG loader_handle)
    {
        /* Find the linked list entry that relates to this device number */
        while (loader_status_list_node != NULL)
        {
            if (loader_status_list_node->loaderHandle == loader_handle)
            {
                break;  /* from while */
            }
            loader_status_list_node = (LOADER_STATUS_LIST_ENTRY*)loader_status_list_node->next;
        }
        return loader_status_list_node;
    }


static void
    NotifyJava_GirgitResourcePoolStatus(_in_ int resourcePoolStatus)
    {
        if(ptrGirgitResourcePoolStatusCallbackMeth != NULLVAL)
        {
            CALL_VOID_METHOD_NPARAMS(gEnv,ptrGirgitResourcePoolStatusCallbackMeth,
                           girgitResourcePoolStatusCallbackObj,
                           0,   /* refs mask */
                           1,   /* num params */
                           (jbyte)resourcePoolStatus);
        }
    }


static void
    NotifyJava_GirgitUpdate(_in_ ULONG updateHandle)
    {
        if(ptrGirgitUpdateCallbackMeth != NULLVAL)
        {
            CALL_VOID_METHOD_NPARAMS(gEnv,ptrGirgitUpdateCallbackMeth,
                           girgitUpdateCallbackObj,
                           0,   /* refs mask */
                           1,   /* num params */
                           (jint)updateHandle);
        }
    }

static void
    NotifyJava_SkinLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status)
    {
        LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

        loader_status_list_entry = GetLoaderStatusListEntry(f_skin_loader_status_list_head,loader_handle);

        if (loader_status_list_entry!= NULL)
        {
            CALL_VOID_METHOD_NPARAMS(gEnv,loader_status_list_entry->methp,
                           loader_status_list_entry->handler,
                           0,   /* refs mask */
                           2,   /* num params */
                           (jint)loaderAction,
                           (jint)status);
        }
    }

static void
    NotifyJava_ThemeCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfThemes)
    {
        LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

        loader_status_list_entry = GetLoaderStatusListEntry(f_theme_catalog_loader_status_list_head,loader_handle);

        if (loader_status_list_entry!= NULL)
        {
            CALL_VOID_METHOD_NPARAMS(gEnv,loader_status_list_entry->methp,
                           loader_status_list_entry->handler,
                           0,   /* refs mask */
                           3,   /* num params */
                           (jint)loaderAction,
                           (jint)status,
                           (jint)numOfThemes);
        }
    }

static void
    NotifyJava_LanguagePackCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks)
    {
        LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

        loader_status_list_entry = GetLoaderStatusListEntry(f_languagepack_catalog_loader_status_list_head,loader_handle);

        if (loader_status_list_entry!= NULL)
        {
            CALL_VOID_METHOD_NPARAMS(gEnv,loader_status_list_entry->methp,
                           loader_status_list_entry->handler,
                           0,   /* refs mask */
                           3,   /* num params */
                           (jint)loaderAction,
                           (jint)status,
                           (jint)numOfLanguagepacks);
        }
    }

static void
    NotifyJava_HouseKeepingLoaderStatus(_in_ ULONG loader_handle, _in_ int status)
    {
        LOADER_STATUS_LIST_ENTRY    *loader_status_list_entry = NULL;

        loader_status_list_entry = GetLoaderStatusListEntry(f_housekeeping_loader_status_list_head,loader_handle);

        if (loader_status_list_entry!= NULL)
        {
            CALL_VOID_METHOD_NPARAMS(gEnv,loader_status_list_entry->methp,
                           loader_status_list_entry->handler,
                           0,   /* refs mask */
                           1,   /* num params */
                           (jint)status);
        }
    }

static jint
    SerialiseGirgitResourcePool(NatEnv* env,RESOURCE_POOL_HANDLE respool_handle,jobject jResourcePool)
    {
        jint jRet = JNI_ERROR;
        JNI_RESOURCE_POOL_OBJREF  jni_resource_pool = NULLVAL;

        jni_resource_pool = (JNI_RESOURCE_POOL_OBJREF)NAT_GET_OBJREF(env, jResourcePool);

        if(jni_resource_pool != NULLVAL)
        {
            NAT_SET_INT(env, jni_resource_pool, resourcePoolID, (jint)respool_handle);
            jRet = JNI_OK;
        }
        return jRet;
    }

static jint
    SerialiseGirgitUpdateInfo(void* env,GIRGIT_LOADER* gim_loader,jobject jUpdateInfo)
    {
        jint                    jRet                    = JNI_ERROR;
        JNI_GIRGIT_UPDATE_INFO_OBJREF jni_girgit_update_info = NULLVAL;

        jni_girgit_update_info = (JNI_GIRGIT_UPDATE_INFO_OBJREF)NAT_GET_OBJREF(env, jUpdateInfo);

        if((jni_girgit_update_info!= NULLVAL) && (gim_loader !=  NULL) && (gim_loader->loader_type == GiM_LOADER_SKIN))
        {
            NAT_SET_INT(env, jni_girgit_update_info, girgitAction, (jint)gim_loader->loader.skin_loader.girgit_action);
            NAT_SET_INT(env, jni_girgit_update_info, updateMode, (jint)gim_loader->loader.skin_loader.update_mode);

            jRet = SerialiseSkinLoader(env,gim_loader,NAT_GET_OBJECT(env,jni_girgit_update_info,sLoader,"Lcom/nds/core/epg/girgitmanager/SkinLoader;"));
        }

        return jRet;
    }

static jint
    SerialiseSkinLoader(void* env,GIRGIT_LOADER* gim_loader,jobject jSkinLoader)
    {
        jint                    jRet                    = JNI_ERROR;
        JNI_SKIN_LOADER_OBJREF jni_skin_laoder        = NULLVAL;

        jni_skin_laoder = (JNI_SKIN_LOADER_OBJREF)NAT_GET_OBJREF(env, jSkinLoader);

        if((jni_skin_laoder != NULLVAL) && (gim_loader != NULL))
        {
            NAT_SET_INT(env, jni_skin_laoder, loaderHandle, (jint)gim_loader->loader_handle);
            NAT_SET_BOOLEAN(env, jni_skin_laoder, tunerRequired, (jint)gim_loader->is_tuner_required);
#ifndef FEATURE_STANDARD_JNI
            uChaiSetFinalizeCallback(env, jSkinLoader, girgitNativeSkinLoaderFinalizer);
#endif
            jRet = JNI_OK;
        }

        return jRet;
    }

static void
    convertStatus(NatEnv* env,GiM_STATUS status,jobject jObjStatus)
    {
        NAT_INT_OBJREF obj_status =   0;

        obj_status = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jObjStatus);
        if (obj_status != NULLVAL)
        {
            switch(status)
            {
                case GiM_OK:
                    NAT_SET_INT(env, obj_status, value, GiM_STATUS_SUCCESS);
                   break;

                case GiM_ASYNCHRONOUS:
                    NAT_SET_INT(env, obj_status, value, GiM_STATUS_PENDING);
                   break;

                 default:
                    NAT_SET_INT(env, obj_status, value, GiM_STATUS_FAILURE);
                    break;
            }
        }
    }

static jint
    populateThemeCatalogObjArray(NatEnv *env, jobjectArray jObjArrayThemetList,
        jint jStartIdx, jint jNumThemes,GIRGIT_THEME_CATALOG* theme_catalog)
    {
        jint                 jRet              = JNI_ERROR ;
        USHORT               iterator              = 0;
        JNI_GiM_THEME_INFO_OBJREF jThemeInfo        = NULLVAL;
        GIRGIT_LOADER        gim_loader        = {0};
        jstring              jTempTheme             = 0;
        jstring              jTempPrevFileName      = 0;
        USHORT                length              = 0;

        if((jObjArrayThemetList != 0) && (theme_catalog != NULL))
        {
            length = NAT_GET_ARRAY_LEN(env, jObjArrayThemetList);

            jRet = JNI_OK;

            for(iterator = 0; ((iterator < jNumThemes) && (iterator < length) &&  (jRet == JNI_OK)); iterator++)
            {
                 jThemeInfo = (JNI_GiM_THEME_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayThemetList, iterator));

                 if(jThemeInfo != NULLVAL)
                 {
                    jTempTheme = JavaStringFromCByteArray(env,theme_catalog->girgit_themes[iterator].theme_name);

                    jThemeInfo = (JNI_GiM_THEME_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayThemetList, iterator));

                    if(jThemeInfo != NULL)
                    {
                        NAT_SET_OBJECT(env, jThemeInfo, themeName, "Ljava/lang/String;", jTempTheme);
                    }

                    jTempPrevFileName = JavaStringFromCByteArray(env,theme_catalog->girgit_themes[iterator].preview_filename);

                    jThemeInfo = (JNI_GiM_THEME_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayThemetList, iterator));

                    if(jThemeInfo != NULL)
                    {
                        NAT_SET_OBJECT(env, jThemeInfo, previewFileName, "Ljava/lang/String;", jTempPrevFileName);

                        NAT_SET_INT(env, jThemeInfo, isBase, (jint)theme_catalog->girgit_themes[iterator].is_base);

                        NAT_SET_INT(env, jThemeInfo, isActive, (jint)theme_catalog->girgit_themes[iterator].is_active);

                       gim_loader.loader_handle = theme_catalog->girgit_themes[iterator].loader_handle;

                       gim_loader.is_tuner_required = theme_catalog->girgit_themes[iterator].is_tuner_required;

                       jRet = SerialiseSkinLoader(env,&gim_loader,NAT_GET_OBJECT(env,jThemeInfo,sLoader,"Lcom/nds/core/epg/girgitmanager/SkinLoader;"));
                    }
                 }
                 else
                 {
                    jRet = JNI_ERROR;
                 }
            }
        }

        return jRet;
    }


static jint
    DeserialiseHouseKeepingActivity(NatEnv* env, jobject jHouseKeppingActivity, HOUSEKEEPING_ACTIVITY* housekeeping_activity)
    {
        jint jRet = JNI_ERROR;
        JNI_HOUSEKEEPING_ACTIVITY_OBJREF jni_housekeeping_activity   = NULLVAL;

        jni_housekeeping_activity = (JNI_HOUSEKEEPING_ACTIVITY_OBJREF)NAT_GET_OBJREF(env, jHouseKeppingActivity);

        if((jni_housekeeping_activity != NULLVAL) && (housekeeping_activity != NULL))
        {
            housekeeping_activity->activity = (jint)NAT_GET_INT(env,jni_housekeeping_activity,activity);

            switch(housekeeping_activity->activity)
            {
                case GIRGIT_HOUSEKEEPING_ACTIVITY_RESOLUTION_CHANGE:
                    housekeeping_activity->value.resolution = (ULONG) NAT_GET_INT(env,jni_housekeeping_activity,resolution);
                    break;

                case GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE:
                    JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env,jni_housekeeping_activity,language,"Ljava/lang/String;"), housekeeping_activity->value.language_info.language.lang, sizeof(GiM_ISO639));
                    housekeeping_activity->value.language_info.image_mirror_type = (UBYTE)NAT_GET_INT(env,jni_housekeeping_activity,imageMirrorType);
                    break;

                default:
                    break;
            }
            jRet = JNI_OK;
        }

        return jRet;
    }

static jint
    populateLanguagePackCatalogObjArray(NatEnv *env, jobjectArray jObjArrayLanguagePackList,
        jint jStartIdx, jint jNumLanguagePacks,GIRGIT_LANGUAGEPACK_CATALOG* languagepack_catalog)
    {
        jint                 jRet              = JNI_ERROR ;
        USHORT               iterator              = 0;
        JNI_GiM_LANGUAGEPACK_INFO_OBJREF jLanguagePackInfo        = NULLVAL;
        GIRGIT_LOADER        gim_loader        = {0};
        jstring              jTempLanguagePack             = 0;
        jstring              jtempLangCode      = 0;
        USHORT                length              = 0;

        if((jObjArrayLanguagePackList != 0) && (languagepack_catalog != NULL))
        {
            length = NAT_GET_ARRAY_LEN(env, jObjArrayLanguagePackList);

            jRet = JNI_OK;

            for(iterator = 0; ((iterator < jNumLanguagePacks) && (iterator < length) &&  (jRet == JNI_OK)); iterator++)
            {
                 jLanguagePackInfo = (JNI_GiM_LANGUAGEPACK_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayLanguagePackList, iterator));

                 if(jLanguagePackInfo != NULLVAL)
                 {
                    jTempLanguagePack = JavaStringFromCByteArray(env,languagepack_catalog->girgit_languagepacks[iterator].languagepack_name);

                    jLanguagePackInfo = (JNI_GiM_LANGUAGEPACK_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayLanguagePackList, iterator));

                    if(jLanguagePackInfo != NULL)
                    {
                        NAT_SET_OBJECT(env, jLanguagePackInfo, languagePackName, "Ljava/lang/String;", jTempLanguagePack);
                    }

                    jtempLangCode = JavaStringFromCDataArray(env, languagepack_catalog->girgit_languagepacks[iterator].lang_code.lang, sizeof(ISO639));

                    jLanguagePackInfo = (JNI_GiM_LANGUAGEPACK_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayLanguagePackList, iterator));

                    if(jLanguagePackInfo != NULL)
                    {
                       NAT_SET_OBJECT(env, jLanguagePackInfo, languageCode, "Ljava/lang/String;", jtempLangCode);

                        NAT_SET_INT(env, jLanguagePackInfo, imageMirrorType, (jint)languagepack_catalog->girgit_languagepacks[iterator].image_mirror_type);

                        NAT_SET_INT(env, jLanguagePackInfo, isActive, (jint)languagepack_catalog->girgit_languagepacks[iterator].is_active);

                       gim_loader.loader_handle = languagepack_catalog->girgit_languagepacks[iterator].loader_handle;

                       gim_loader.is_tuner_required = languagepack_catalog->girgit_languagepacks[iterator].is_tuner_required;

                       jRet = SerialiseSkinLoader(env,&gim_loader,NAT_GET_OBJECT(env,jLanguagePackInfo,sLoader,"Lcom/nds/core/epg/girgitmanager/SkinLoader;"));
                    }
                 }
                 else
                 {
                    jRet = JNI_ERROR;
                 }
            }
        }

        return jRet;
    }


