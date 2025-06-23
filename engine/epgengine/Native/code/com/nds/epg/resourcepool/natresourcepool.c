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
*  Project Name             :  Resource Pool                                       *
*  Task/Module Name         :                                                 *
*  File Name                :                                                 *
*  Author                   :  Pranay J                                        *
*  Originated               :                                                 *
*                                                                             *
*  Description              :                                                 *
*******************************************************************************/

/* System common headers */
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "api_cmm.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "natutil.h"
#include "jni.h"

#include "natresourcepool.h"
#include "resourcepool.h"
#include "applog.h"

#define RESOURCEPOOL_INSTANCE(env, jthis)  ((JNI_RESOURCE_POOL_OBJREF) (NAT_GET_OBJREF(env, jthis)))

#ifndef MIN
# define MIN(a,b) ((a) > (b) ? (b) : (a))
#endif

static JNI_RESOURCE_POOL_LISTENER_LIST *f_resourcepool_listener_list_head = NULL;

static NatEnv *gEnv = NULL;


static void
    NotifyJava_ResourcePoolUpdate(RP_CHANGE_SUMMARY* summary, void* user_data);

static jboolean
    SerialiseColor(NatEnv* env,ULONG rgbx,jobject jColor);

static JNI_RESOURCE_POOL_LISTENER_LIST*
    CreateListenerList(void);

static void
    DeleteListenerList(JNI_RESOURCE_POOL_LISTENER_LIST* listener_list);

static JNI_RESOURCE_POOL_LISTENER_LIST*
    GetListenerList(ULONG resource_pool_id);


#if 0
jint
NATRESOURCEPOOL_natResourceCount(void *env , jobject jResPoolObj, jint jResourcePoolID, jint jResourceSchemaFilter)
{
    STATUS              ret_status           =   ERROR;
    jint                ret_int              =   0;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natResourceCount "));

    ret_status = RPAPIGetResourceCount(jResourcePoolID, jResourceSchemaFilter, (ULONG*)&ret_int);
    if(ret_status != OK)
    {
        ret_int = JNI_ERROR;
    }

    RP_DBG(("NATRESOURCEPOOL_natResourceCount -> ret_status = %d, ResourcePoolId = %ld, ResourceSchemaFilter = 0x%x, Count = %ld ",
                                ret_status, jResourcePoolID, jResourceSchemaFilter, ret_int));

    RP_EXIT_DBG(("NATRESOURCEPOOL_natResourceCount "));
    return ret_int;
}
#endif

NATEXPORT void NATCALL NATRESOURCEPOOL_natRegisterResourcePoolUpdateListener(NatEnv *env, jobject jResPoolObj,jint jResourcePoolID,jobject jResourcePoolUpdateHandler)
{
#ifndef FEATURE_STANDARD_JNI
    int meth_index = 0;
#endif
    NAT_CLASSREF                       clsp = NULLVAL;
    JNI_RESOURCE_POOL_UPDATE_HANDLER_OBJREF jni_resourcepool_update_handler = NULLVAL;
    JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY   *resourcepool_listener_list_entry = NULL;
    JNI_RESOURCE_POOL_LISTENER_LIST         *resourcepool_listener_list = NULL;

    /* Create a new listener entry */
    resourcepool_listener_list_entry = (JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY*)PDalloc(sizeof (JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY));

    if((resourcepool_listener_list_entry != NULL)  &&(env != NULL))
    {
        clsp  = NAT_GET_OBJCLASSREF(env, jResourcePoolUpdateHandler);
        if(clsp != NULLVAL)
        {
            resourcepool_listener_list_entry->handler       = jResourcePoolUpdateHandler;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif      
            resourcepool_listener_list_entry->methp         = NAT_GET_METHOD(env, clsp, meth_index,"resourcePoolUpdate", "(B[I)V" );
            jni_resourcepool_update_handler                 = (JNI_RESOURCE_POOL_UPDATE_HANDLER_OBJREF)NAT_GET_OBJREF(env, jResourcePoolUpdateHandler);
            resourcepool_listener_list_entry->schemaMask    = RESOURCE_SCHEMA_FILTER_ALL;/*jni_resourcepool_update_handler->jSchemaMask;*/

            resourcepool_listener_list = GetListenerList(jResourcePoolID);

            if(resourcepool_listener_list == NULL)
            {
                /* Create a new listener list */
                resourcepool_listener_list = CreateListenerList();
                if(resourcepool_listener_list != NULL)
                {
                    resourcepool_listener_list->resourcePoolID = jResourcePoolID;

                    /* Initialise the Head */
                    resourcepool_listener_list_entry->next = NULL;
                    resourcepool_listener_list->resourcepool_listener_list_entry_head = resourcepool_listener_list_entry;

                    /* Register the listener only once with Resource Pool */
                    gEnv = env;
                    RPAPIRegisterResourcePoolUpdateListener(resourcepool_listener_list->resourcePoolID,NotifyJava_ResourcePoolUpdate,RESOURCE_SCHEMA_FILTER_ALL);
                }
            }
            else
            {
                /* link into existing list */
                resourcepool_listener_list_entry->next = (JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY*)resourcepool_listener_list->resourcepool_listener_list_entry_head;
                resourcepool_listener_list->resourcepool_listener_list_entry_head = resourcepool_listener_list_entry;
            }
        }
    }
    else
    {
        /* TODO : out of memory */
    }
}

NATEXPORT void NATCALL NATRESOURCEPOOL_natDeregisterResourcePoolUpdateListener(NatEnv *env, jobject jResPoolObj,jint jResourcePoolID,jobject jResourcePoolUpdateHandler)
{
    JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY   *resourcepool_listener_list_entry = NULL;
    JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY   *prev_resourcepool_listener_list_entry  = NULL;
    JNI_RESOURCE_POOL_LISTENER_LIST         *resourcepool_listener_list = NULL;

    resourcepool_listener_list = GetListenerList(jResourcePoolID);

    if(resourcepool_listener_list != NULL)
    {
        resourcepool_listener_list_entry = resourcepool_listener_list->resourcepool_listener_list_entry_head;
        /* Remove this listener from our list */
        while (resourcepool_listener_list_entry != NULL)
        {
            if (resourcepool_listener_list_entry->handler == jResourcePoolUpdateHandler)
            {
                if (resourcepool_listener_list_entry == resourcepool_listener_list->resourcepool_listener_list_entry_head)
                {
                    /* reset the head */
                    resourcepool_listener_list->resourcepool_listener_list_entry_head = (JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY*)resourcepool_listener_list_entry->next;
                }
                else
                {
                    /* link previous and next elements */
                    prev_resourcepool_listener_list_entry->next = resourcepool_listener_list_entry->next;
                }
                PDfree(resourcepool_listener_list_entry);
                if(resourcepool_listener_list->resourcepool_listener_list_entry_head == NULL)
                {
                    /* Deregister the listener and delete listener list*/
                    RPAPIDeregisterResourcePoolUpdateListener(jResourcePoolID,NotifyJava_ResourcePoolUpdate);
                    DeleteListenerList(resourcepool_listener_list);
                }
                break;  /* from while */
            }
            prev_resourcepool_listener_list_entry = resourcepool_listener_list_entry;
            resourcepool_listener_list_entry = (JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY*)resourcepool_listener_list_entry->next;
        }
    }
}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitURLSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jURLResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_URL_RESOURCE_OBJREF jni_url_resource       =   NULLVAL;
    jstring jtempUrl                = 0;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitURLSchemaResourceData "));

    jni_url_resource = (JNI_URL_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jURLResourceObj);

    if (NULLVAL != jni_url_resource)
    {
        ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
        if (ret_status == OK)
        {
            NAT_SET_INT(env, jni_url_resource, resourceID, jResourceID);
            NAT_SET_INT(env, jni_url_resource, resourcePoolID, jResourcePoolID);
            jtempUrl = JavaStringFromCDataArray(env, nat_resource_data.url_girgit_resource.url_byte,
                             nat_resource_data.url_girgit_resource.size);
            
            jni_url_resource = (JNI_URL_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jURLResourceObj);
            if (NULLVAL != jni_url_resource)
            {
                NAT_SET_OBJECT(env, jni_url_resource, url, "Ljava/lang/String;", jtempUrl);
                NAT_SET_INT(env, jni_url_resource, urlType, (jint)nat_resource_data.url_girgit_resource.url_type);             
                ret_bool                    = TRUE;
            }
        }
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitURLSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitFontSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jFontResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_FONT_RESOURCE_OBJREF jni_font_resource      =   NULLVAL;
    jstring jtempFontName                = 0;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitFontSchemaResourceData "));

    jni_font_resource = (JNI_FONT_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jFontResourceObj);

    if (NULLVAL != jni_font_resource)
    {
        ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
        if (ret_status == OK)
        {
            NAT_SET_INT(env, jni_font_resource, resourceID, jResourceID);
            NAT_SET_INT(env, jni_font_resource, resourcePoolID, jResourcePoolID);
            jtempFontName   = JavaStringFromCDataArray(env, nat_resource_data.font_girgit_resource.font_file_name,nat_resource_data.font_girgit_resource.font_file_name_size);
            jni_font_resource = (JNI_FONT_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jFontResourceObj);
            if (NULLVAL != jni_font_resource)
            {
                NAT_SET_OBJECT(env, jni_font_resource, fontFileName, "Ljava/lang/String;", jtempFontName);
                NAT_SET_INT(env, jni_font_resource, fontSize, (jint)nat_resource_data.font_girgit_resource.font_size);
                NAT_SET_INT(env, jni_font_resource, ascent, (jint)nat_resource_data.font_girgit_resource.ascent);
                NAT_SET_INT(env, jni_font_resource, descent, (jint)nat_resource_data.font_girgit_resource.descent);
                ret_bool                            = TRUE;
            }
        }
    }
    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitFontSchemaResourceData "));
    return ret_bool;

}

static jboolean
    SerialiseColor(NatEnv* env,ULONG rgbx,jobject jColor)
    {
        jboolean            jRet        = FALSE;
        JNI_COLOR_OBJREF jni_color = NULLVAL;

            jni_color = (JNI_COLOR_OBJREF)NAT_GET_OBJREF(env, jColor);
            if(jni_color != NULLVAL)
            {
                NAT_SET_INT(env, jni_color, a, (jint)(rgbx & 0xFF));            
                NAT_SET_INT(env, jni_color, b, (jint)((rgbx>>8) & 0xFF));            
                NAT_SET_INT(env, jni_color, g, (jint)((rgbx>>16) & 0xFF));            
                NAT_SET_INT(env, jni_color, r, (jint)((rgbx>>24) & 0xFF));                    
                jRet = TRUE;
            }

        return jRet;
    }

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitColorSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jColorResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_COLOR_RESOURCE_OBJREF jni_color_resource     =   NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitColorSchemaResourceData "));

    jni_color_resource = (JNI_COLOR_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jColorResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_color_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_color_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_color_resource, resourcePoolID, jResourcePoolID);
        ret_bool = SerialiseColor(env, nat_resource_data.color_girgit_resource.rgbx, NAT_GET_OBJECT(env,jni_color_resource,color,"Ljava/awt/Color;"));
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitColorSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitStringSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jStringResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_STRING_RESOURCE_OBJREF jni_string_resource        =   NULLVAL;
    jstring jtempString                = 0;
    jstring jtempLangCode              = 0;
    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitStringSchemaResourceData "));

    jni_string_resource = (JNI_STRING_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jStringResourceObj);

    if (NULLVAL != jni_string_resource)
    {
        ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
        if (ret_status == OK)
        {
            NAT_SET_INT(env, jni_string_resource, resourceID, jResourceID);
            NAT_SET_INT(env, jni_string_resource, resourcePoolID, jResourcePoolID);
            jtempString = JavaStringFromCDataArray(env, nat_resource_data.string_girgit_resource.string_char,nat_resource_data.string_girgit_resource.size);
            jni_string_resource = (JNI_STRING_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jStringResourceObj);
            if (NULLVAL != jni_string_resource)
            {
                NAT_SET_OBJECT(env, jni_string_resource, string, "Ljava/lang/String;", jtempString);
            }
            jtempLangCode = JavaStringFromCDataArray(env, nat_resource_data.string_girgit_resource.lang_code.lang, sizeof(ISO639));
            jni_string_resource = (JNI_STRING_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jStringResourceObj);
            if (NULLVAL != jni_string_resource)
            {
                NAT_SET_OBJECT(env, jni_string_resource, languageCode, "Ljava/lang/String;", jtempLangCode);
            }
            ret_bool = TRUE;
        }
    }
    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitStringSchemaResourceData "));
    return ret_bool;
}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitImageSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jImageResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_IMAGE_RESOURCE_OBJREF jni_image_resource     =   NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitImageSchemaResourceData "));

    jni_image_resource = (JNI_IMAGE_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jImageResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_image_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_image_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_image_resource, resourcePoolID, jResourcePoolID);
        NAT_SET_INT(env, jni_image_resource, cachePriority, (jint)nat_resource_data.image_girgit_resource.cache_priority);
        NAT_SET_INT(env, jni_image_resource, imageType, (jint)nat_resource_data.image_girgit_resource.image_type);
        NAT_SET_INT(env, jni_image_resource, mirrorType, (jint)nat_resource_data.image_girgit_resource.mirror_type);
        NAT_SET_INT(env, jni_image_resource, palleteSource, (jint)nat_resource_data.image_girgit_resource.pallete_source);		
        ret_bool                                = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitImageSchemaResourceData "));
    return ret_bool;

}

/***********************************************************************************************
These API should be used just to verify if the resource is present in this Resource Pool
Screen data can be seperately queried using NATRESOURCEPOOL_natGetResourceData
Also see Resource.java
***********************************************************************************************/
NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitScreenSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jScreenResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_SCREEN_RESOURCE_OBJREF jni_screen_resource =  NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitScreenSchemaResourceData "));

    jni_screen_resource = (JNI_SCREEN_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jScreenResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_screen_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_screen_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_screen_resource, resourcePoolID, jResourcePoolID);
        ret_bool                        = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitScreenSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitContextSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jContextResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_CONTEXT_RESOURCE_OBJREF jni_context_resource =  NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitContextSchemaResourceData "));

    jni_context_resource = (JNI_CONTEXT_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jContextResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_context_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_context_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_context_resource, resourcePoolID, jResourcePoolID);
        ret_bool                        = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitContextSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitAnimationMapSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jAnimationMapResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_ANIMATIONMAP_RESOURCE_OBJREF jni_animationmap_resource      =   NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitAnimationMapSchemaResourceData "));

    jni_animationmap_resource = (JNI_ANIMATIONMAP_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jAnimationMapResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_animationmap_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_animationmap_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_animationmap_resource, resourcePoolID, jResourcePoolID);
        ret_bool                        = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitAnimationMapSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitAnimationSchemeSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jAnimationSchemeResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_ANIMATIONSCHEME_RESOURCE_OBJREF jni_animationscheme_resource       =   NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitAnimationSchemeSchemaResourceData "));

    jni_animationscheme_resource = (JNI_ANIMATIONSCHEME_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jAnimationSchemeResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_animationscheme_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_animationscheme_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_animationscheme_resource, resourcePoolID, jResourcePoolID);
        ret_bool                        = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitAnimationSchemeSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitStyleSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jStyleResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_STYLE_RESOURCE_OBJREF jni_style_resource     =   NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitStyleSchemaResourceData "));

    jni_style_resource = (JNI_STYLE_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jStyleResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_style_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_style_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_style_resource, resourcePoolID, jResourcePoolID);
        ret_bool                        = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitStyleSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetGirgitGroupSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jGroupResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_GROUP_RESOURCE_OBJREF jni_group_resource     =   NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetGirgitGroupSchemaResourceData "));

    jni_group_resource = (JNI_GROUP_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jGroupResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_group_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_group_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_group_resource, resourcePoolID, jResourcePoolID);
        ret_bool                        = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetGirgitGroupSchemaResourceData "));
    return ret_bool;

}

NATEXPORT jboolean NATCALL
NATRESOURCEPOOL_natGetCustomSchemaResourceData(NatEnv *env , jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject jCustomResourceObj)
{
    STATUS              ret_status              =   ERROR;
    jboolean            ret_bool                =   FALSE;
    RESOURCEDATA        nat_resource_data       =   {{0}};
    JNI_CUSTOM_RESOURCE_OBJREF jni_custom_resource        =   NULLVAL;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetCustomSchemaResourceData "));

    jni_custom_resource = (JNI_CUSTOM_RESOURCE_OBJREF)NAT_GET_OBJREF(env, jCustomResourceObj);

    ret_status = RPAPIGetResource(jResourcePoolID, jResourceSchemaID, jResourceID, &nat_resource_data);
    if((ret_status == OK) && (jni_custom_resource != NULLVAL))
    {
        NAT_SET_INT(env, jni_custom_resource, resourceID, jResourceID);
        NAT_SET_INT(env, jni_custom_resource, resourcePoolID, jResourcePoolID);
        ret_bool                        = TRUE;
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetCustomSchemaResourceData "));
    return ret_bool;

}


/************************************************************************
Get Resource Data from offset value
************************************************************************/
NATEXPORT jbyteArray NATCALL
NATRESOURCEPOOL_natGetResourceData(NatEnv *env, jobject jResPoolObj, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jint offset, jint size)
{
    STATUS      ret_status              =   ERROR;
    UBYTE       *nat_resource_data      =   NULL;
    ULONG       nat_size = MAX_NAT_RESOURCE_DATA_SIZE;
    jbyteArray  jResourceData  = 0;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetImageSchemaResourceData "));

    ret_status = RPAPIGetResourceData(jResourcePoolID, jResourceSchemaID, jResourceID, offset, &nat_resource_data,&nat_size);
    if((ret_status == OK) &&
        (nat_resource_data != NULL) &&
        (nat_size > 0))
    {
        size = MIN((ULONG)nat_size, (ULONG)size);
        jResourceData =  JavaByteArrayFromCDataArray(env,nat_resource_data, size);
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetImageSchemaResourceData "));
    return jResourceData;

}

NATEXPORT jint NATCALL
NATRESOURCEPOOL_natGetPalette(NatEnv *env, jobject jResPoolObj, jint jResourcePoolID, jobject jPaletteObj)
{
    STATUS ret_status = ERROR;
    jint jRet = JNI_ERROR;
    ULONG *color_palette = NULL;
    ULONG color_cnt = 0;
    JNI_COLOR_PALETTE_OBJREF jni_color_palette = NULLVAL;
    jintArray palette = 0;
    UBYTE pal_mode = 0;

    RP_ENTRY_DBG(("NATRESOURCEPOOL_natGetImageSchemaResourceData "));

    if (0 != jPaletteObj)
    {
        jni_color_palette = (JNI_COLOR_PALETTE_OBJREF)NAT_GET_OBJREF(env, jPaletteObj);

        /* Get the color count */
        if (NULLVAL != jni_color_palette)
        {
            ret_status = RPAPIGetResourceCount(jResourcePoolID, RESOURCE_SCHEMA_FILTER_GIRGIT_COLOR, &color_cnt);
            if ((OK == ret_status) && (color_cnt > 0))
            {
                color_palette = (ULONG *)APIMalloc(sizeof(ULONG) * color_cnt);
                if (color_palette != NULL)
                {
                    /* get the palatte  info */
                    ret_status = RPAPIGetPalette(jResourcePoolID, color_palette, &color_cnt, &pal_mode);
                    if (ret_status == OK)
                    {
                        NAT_SET_INT(env,jni_color_palette,colorMode,pal_mode);
                        palette = JavaIntArrayFromCLongArray(env, color_palette, (USHORT)color_cnt);
                        jni_color_palette = (JNI_COLOR_PALETTE_OBJREF)NAT_GET_OBJREF(env, jPaletteObj);
                        if (NULLVAL != jni_color_palette)
                        {
                            NAT_SET_OBJECT(env, jni_color_palette, palette, "[I", palette);                        
                            jRet = JNI_OK;
                        }
                    }
                     APIFree(color_palette);
                 }
             }
        }
    }

    RP_EXIT_DBG(("NATRESOURCEPOOL_natGetImageSchemaResourceData "));
    return jRet;
}

static void NotifyJava_ResourcePoolUpdate(RP_CHANGE_SUMMARY* summary, void* user_data)
{
    JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY   *resourcepool_listener_list_entry = NULL;
    JNI_RESOURCE_POOL_LISTENER_LIST *resourcepool_listener_list = NULL;
    RESOURCE_SCHEMA_FILTER schema_filter = RESOURCE_SCHEMA_FILTER_NONE;
    jintArray resource_id_list = 0;

    resourcepool_listener_list = GetListenerList(summary->RP_ID);
    schema_filter = RESOURCEPOOL_GET_SCHEMA_MASK(summary->schema_id);
    if(resourcepool_listener_list != NULL)
    {
        resourcepool_listener_list_entry = resourcepool_listener_list->resourcepool_listener_list_entry_head;
        while(resourcepool_listener_list_entry != NULL)
        {
            if(((resourcepool_listener_list_entry->schemaMask)&(schema_filter))==(schema_filter)||
                ((resourcepool_listener_list_entry->schemaMask)&(schema_filter))==(resourcepool_listener_list_entry->schemaMask))
            {
                if((summary->RID_list != NULL)&&(summary->number_of_resources != 0))
                {
                    resource_id_list = JavaIntArrayFromCLongArray(gEnv, summary->RID_list, (USHORT)summary->number_of_resources);
                }

                CALL_VOID_METHOD_NPARAMS(gEnv,resourcepool_listener_list_entry->methp,
                               resourcepool_listener_list_entry->handler,
                               0x02,   /* refs mask */
                               2,   /* num params */
                               (jbyte)summary->schema_id,
                               (jintArray)resource_id_list);

            }
            resourcepool_listener_list_entry = (JNI_RESOURCE_POOL_LISTENER_LIST_ENTRY*)resourcepool_listener_list_entry->next;
        }
    }
}

static JNI_RESOURCE_POOL_LISTENER_LIST* CreateListenerList(void)
{
    JNI_RESOURCE_POOL_LISTENER_LIST *resourcepool_listener_list = NULL;

    resourcepool_listener_list = (JNI_RESOURCE_POOL_LISTENER_LIST*)PDalloc(sizeof (JNI_RESOURCE_POOL_LISTENER_LIST));

    /* Update f_resourcepool_listener_list_head  */
    resourcepool_listener_list->next = (JNI_RESOURCE_POOL_LISTENER_LIST*)f_resourcepool_listener_list_head;
    f_resourcepool_listener_list_head = resourcepool_listener_list;

    return resourcepool_listener_list;
}

static void DeleteListenerList(JNI_RESOURCE_POOL_LISTENER_LIST* listener_list)
{
    JNI_RESOURCE_POOL_LISTENER_LIST *resourcepool_listener_list = f_resourcepool_listener_list_head;
    JNI_RESOURCE_POOL_LISTENER_LIST *prev_resourcepool_listener_list = NULL;

    while(resourcepool_listener_list != NULL)
    {
        if(resourcepool_listener_list == listener_list)
        {
            if (resourcepool_listener_list == f_resourcepool_listener_list_head)
            {
                /* reset the head */
                f_resourcepool_listener_list_head = (JNI_RESOURCE_POOL_LISTENER_LIST*)resourcepool_listener_list->next;
            }
            else
            {
                /* link previous and next elements */
                prev_resourcepool_listener_list->next = resourcepool_listener_list->next;
            }
            PDfree(resourcepool_listener_list);
            break;
        }
        prev_resourcepool_listener_list = resourcepool_listener_list;
        resourcepool_listener_list = (JNI_RESOURCE_POOL_LISTENER_LIST*)resourcepool_listener_list->next;
    }
}

static JNI_RESOURCE_POOL_LISTENER_LIST* GetListenerList(ULONG resource_pool_id)
{
    JNI_RESOURCE_POOL_LISTENER_LIST *resourcepool_listener_list = f_resourcepool_listener_list_head;
    JNI_RESOURCE_POOL_LISTENER_LIST *return_resourcepool_listener_list = NULL;

    while(resourcepool_listener_list != NULL)
    {
        if(resourcepool_listener_list->resourcePoolID == resource_pool_id)
        {
            return_resourcepool_listener_list = resourcepool_listener_list;
            break;
        }
        resourcepool_listener_list = (JNI_RESOURCE_POOL_LISTENER_LIST*)resourcepool_listener_list->next;
    }

    return return_resourcepool_listener_list;
}


