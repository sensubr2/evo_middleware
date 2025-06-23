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
*  File Name           :  natfolder.c                                         *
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
*  $Revision:   1.0  $$Author:     $$Date:   Sept 13 2012 13:08:10  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiprov.h"
#include "apiofs.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtvtag.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

#include "com_nds.h"
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natlocator.h"
#include "natutil.h"
#include "natxtvsi.h"
#include "natpurchase.h"
#include "natdvbstringutil.h"

#include "natfolder.h"

#include "applog.h"

static STATUS DeserialiseFilter(NatEnv* env, jobject filterObject, ULONG *filter_type, ULONG *sort_type, ULONG *sort_order);
static STATUS DeSerialiseFolderContentProperties(NatEnv* env, jobject jContentCollectionFolderObject, FOLDER_CONTENT_INFO* content_info);
static STATUS SerialiseFolderContentProperties (NatEnv* env, jobject jContentCollectionFolderObject, FOLDER_CONTENT_INFO* content_info);

NATEXPORT jint NATCALL NATCONTENT_natCreateContentCollection(NatEnv* env, jobject thisObject , jobject jContentCollectionFolderObject)
{
    jint                jRet                = JNI_ERROR;
    STATUS              status              = ERROR;
    FOLDER_CONTENT_INFO content_info        = {0};

    status = DeSerialiseFolderContentProperties(env, jContentCollectionFolderObject,&content_info);

    if (status == OK)
    {
        status = ENGAPIXtvTagCreateContentCollection(&content_info);
    }

    if (status == OK)
    {
        if (OK == SerialiseFolderContentProperties(env,jContentCollectionFolderObject,&content_info))
        {
            jRet = JNI_OK;
        }
    }
    else
    {
        jRet = status;
    }
    return jRet;
}


NATEXPORT jint NATCALL NATCONTENT_natUpdateFolderProperty(NatEnv* env, jobject thisObject, jint tagId, jobject jContentCollectionPropertyObject)
{
    jint jRet                               = JNI_ERROR;
    STATUS status                           = ERROR;
    JNI_FOLDER_PROPERTY_REF jni_property    = NULLVAL;
    FOLDER_CONTENT_INFO folder_property     = {0};
    NAT_BOOLEAN_OBJREF lockObj = NULLVAL;
    NAT_INT_OBJREF timeObj = NULLVAL;
    jstring name = 0;
    jboolean lock_enabled = 0;
    jint mask = 0;

    jni_property = (JNI_FOLDER_PROPERTY_REF)NAT_GET_OBJREF(env, jContentCollectionPropertyObject);
    folder_property.tag_id = tagId;

    if (jni_property != NULLVAL)
    {
        mask = NAT_GET_INT(env, jni_property, propertyMask);
        name = NAT_GET_OBJECT(env, jni_property, name, "Ljava/lang/String;");
        JavaStringToCUBYTEArray(env, name, folder_property.folder_name, MAX_FOLDER_NAME_LENGTH);

        timeObj = (NAT_INT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env,jni_property,creationTime,"Ljava/lang/Integer;"));
        if (timeObj != NULLVAL)
        {
            folder_property.creation_time = NAT_GET_INT (env, timeObj, value);
        }

        lockObj = (NAT_BOOLEAN_OBJREF) NAT_GET_OBJREF(env,NAT_GET_OBJECT(env,jni_property,lockEnabled, "Ljava/lang/Boolean"));
        if (lockObj != NULLVAL)
        {
            lock_enabled = NAT_GET_BOOLEAN (env,lockObj,value);
        }
        folder_property.is_locked = lock_enabled;

        status = ENGAPIXtvTagUpdateFolderProperty(&folder_property, mask);
        if (status == OK)
        {
            jRet = JNI_OK;
        }

    }
    return jRet;
}



NATEXPORT jint NATCALL NATCONTENT_natGetSize(NatEnv *env, jobject thisObject, jint tagId)
{

    ULONG size = 0;
    STATUS status = ERROR;
    status = ENGAPIXtvTagGetSizeOfFolder(tagId,&size);
    return (jint)size;
}

NATEXPORT jint NATCALL NATCONTENT_natGetFolderListSize(NatEnv *env, jobject thisObject, jobject filterObject)
{
    STATUS status = ERROR;
    ULONG size = 0;
    ULONG filter_type = 0;
    ULONG sort_type = 0;
    ULONG sort_order = 0;

    if (OK == DeserialiseFilter(env,filterObject,&filter_type,&sort_type,&sort_order))
    {
        status = ENGAPIXtvTagGetNumberOfFolders(filter_type,sort_type,sort_order,&size);
    }

    return ((status == OK) ? (jint)size : JNI_ERROR);
}

NATEXPORT jboolean NATCALL NATCONTENT_natAddEventToFolder(NatEnv *env,jobject thisObject, jobject eventLocatorObject, jint tag)
{
    STATUS status = ERROR;
    LOCATOR event_locator = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,eventLocatorObject,&event_locator);
    if (status == OK)
    {
        status = ENGAPIXtvTagAddEventToCollection(tag,event_locator);
    }

    return ((status == OK)? TRUE : FALSE);
}

NATEXPORT jint NATCALL NATCONTENT_natGetEventLocatorAtIndex(NatEnv *env,jobject thisObject, jint tag_id, jint indx, jobject eventLocatorObject)
{
    STATUS status = ERROR;
    LOCATOR event_locator = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,eventLocatorObject,&event_locator);

    if (status == OK)
    {
        status = ENGAPIXtvTagGetElementAtIndex(tag_id,indx,&event_locator);
        if (status == OK)
        {
            status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,eventLocatorObject,&event_locator);
        }
    }

    return status;
}

NATEXPORT jboolean NATCALL NATCONTENT_natIsEventPresent(NatEnv *env,jobject thisObject, jint tag_id,jobject eventLocatorObject)
{

    jboolean jStatus = FALSE;
    STATUS status = ERROR;
    LOCATOR event_locator = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,eventLocatorObject,&event_locator);
    if (status == OK)
    {
        jStatus = ENGAPIXtvTagIsEventInFolder(tag_id,&event_locator);
    }

    return ((jStatus == TRUE)? TRUE : FALSE);
}

NATEXPORT jint NATCALL NATCONTENT_natGetFolderPropertiesAtIndex(NatEnv *env, jobject thisObject, jint index, jobject jFolderObject,jobject filterObject)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    FOLDER_CONTENT_INFO folder_property = {0};
    ULONG filter_type = 0;
    ULONG sort_type = 0;
    ULONG sort_order = 0;

    if (OK == DeserialiseFilter(env,filterObject,&filter_type,&sort_type,&sort_order))
    {
        status = ENGAPIXtvTagGetFolderPropertiesAtIndex(index,filter_type,sort_type,sort_order,&folder_property);

        status |= SerialiseFolderContentProperties(env, jFolderObject, &folder_property);
    }
    if (status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jboolean NATCALL NATCONTENT_natRemoveEventFromFolder(NatEnv* env,jobject thisObject, jint tagId, jobject eventLocatorObject)
{
    STATUS status = ERROR;
    jboolean jStatus = FALSE;
    LOCATOR event_locator;
    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,eventLocatorObject,&event_locator);

    if (status == OK)
    {
        jStatus = ENGAPIXtvTagRemoveEventFromCollection(tagId,&event_locator);
    }
    return ((jStatus == TRUE)? TRUE : FALSE);
}

NATEXPORT jboolean NATCALL NATCONTENT_natRemoveAllEventsInFolder(NatEnv* env,jobject thisObject, jint tagId)
{
    jboolean jStatus = FALSE;
    jStatus = ENGAPIXtvTagRemoveAllElements(tagId);
    return ((jStatus == TRUE)? TRUE : FALSE);
}


static STATUS DeserialiseFilter(NatEnv* env, jobject filterObject, ULONG *filter_type, ULONG *sort_type, ULONG *sort_order)
{
    JNI_FOLDER_FILTER_REF jni_filter_property = NULLVAL;
    JNI_FOLDER_SORT_REF jni_sort_criteria = NULLVAL;
    jobject sortObj = 0;
    STATUS status = ERROR;

    jni_filter_property = (JNI_FOLDER_FILTER_REF )NAT_GET_OBJREF(env,filterObject);
    if (jni_filter_property != NULLVAL)
    {
        *filter_type = NAT_GET_INT(env,jni_filter_property,filterType);
        sortObj = NAT_GET_OBJECT(env, jni_filter_property, sortCriteria, "Lcom/nds/epg/content/management/SortCriteria");
        jni_sort_criteria = (JNI_FOLDER_SORT_REF)NAT_GET_OBJREF(env,sortObj);
        if (jni_sort_criteria != NULLVAL)
        {
            *sort_type = NAT_GET_INT(env, jni_sort_criteria, sortType);
            *sort_order = NAT_GET_INT(env,jni_sort_criteria, sortOrder);
            status = OK;
        }
    }
    return status;
}

static STATUS DeSerialiseFolderContentProperties(NatEnv* env, jobject jContentCollectionFolderObject, FOLDER_CONTENT_INFO* content_info)
{
    STATUS status                           = ERROR;
    JNI_FOLDER_CONTENT_REF jni_content      = NULLVAL;
    JNI_FOLDER_PROPERTY_REF jni_property    = NULLVAL;
    jobject propertyObj = 0;
    NAT_BOOLEAN_OBJREF lockObj = NULLVAL;
    jboolean lock_enabled = FALSE;
    jstring jName = 0;

    jni_content = (JNI_FOLDER_CONTENT_REF)NAT_GET_OBJREF(env, jContentCollectionFolderObject);

    if(jni_content != NULL)
    {
        propertyObj = NAT_GET_OBJECT(env,jni_content,property, "Lcom/nds/epg/content/management/ContentCollectionPropertyImpl");

        jni_property = (JNI_FOLDER_PROPERTY_REF)NAT_GET_OBJREF(env,propertyObj);
        if (jni_property != NULL)
        {
            jName = NAT_GET_OBJECT(env,jni_property,name,"Ljava/lang/String;");
            if (jName != 0)
            {
                JavaStringToCUBYTEArray(env, jName, content_info->folder_name, MAX_FOLDER_NAME_LENGTH);
            }

            lockObj = (NAT_BOOLEAN_OBJREF) NAT_GET_OBJREF(env,NAT_GET_OBJECT(env,jni_property,lockEnabled, "Ljava/lang/Boolean"));
            if (lockObj != NULL)
            {
                lock_enabled = NAT_GET_BOOLEAN (env,lockObj,value);
            }
            content_info->is_locked = lock_enabled;
            status = OK;
        }
    }
    return status;
}

static STATUS SerialiseFolderContentProperties (NatEnv* env, jobject jContentCollectionFolderObject, FOLDER_CONTENT_INFO* content_info)
{
    STATUS status                               = ERROR;
    JNI_FOLDER_CONTENT_REF jni_folder_ref       = NULLVAL;
    JNI_FOLDER_PROPERTY_REF jni_property_ref    = NULLVAL;
    jobject propertyObj = 0;
    NAT_BOOLEAN_OBJREF lock_obj_ref = NULLVAL;
    NAT_INT_OBJREF time_obj_ref = NULLVAL;

    jni_folder_ref = (JNI_FOLDER_CONTENT_REF)NAT_GET_OBJREF(env, jContentCollectionFolderObject);
    if ((jni_folder_ref != NULLVAL) && (content_info != NULL ))
    {
        NAT_SET_INT(env, jni_folder_ref, tagId,content_info->tag_id);
        propertyObj = NAT_GET_OBJECT(env, jni_folder_ref, property, "Lcom/nds/epg/content/management/ContentCollectionPropertyImpl;");
        jni_property_ref = (JNI_FOLDER_PROPERTY_REF)NAT_GET_OBJREF(env, propertyObj);
        if (jni_property_ref != NULLVAL)
        {
            lock_obj_ref = (NAT_BOOLEAN_OBJREF) NAT_GET_OBJREF(env,NAT_GET_OBJECT(env,jni_property_ref,lockEnabled, "Ljava/lang/Boolean"));
            if (lock_obj_ref != NULLVAL)
            {
                NAT_SET_BOOLEAN(env, lock_obj_ref, value, content_info->is_locked);
            }
            time_obj_ref = (NAT_INT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env,jni_property_ref,creationTime,"Ljava/lang/Integer;"));
            if (time_obj_ref != NULLVAL)
            {
                NAT_SET_INT(env, time_obj_ref, value, content_info->creation_time);
            }
            NAT_SET_OBJECT(env,jni_property_ref, name,"Ljava/lang/String;" ,JavaStringFromCByteArray(env,content_info->folder_name));
        }
        status = OK;

    }
    return status;
}





