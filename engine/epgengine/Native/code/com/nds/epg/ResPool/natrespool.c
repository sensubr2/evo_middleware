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
*  Task/Module Name    :  Native part of Resource Pool Module                 *
*  File Name           :  NatResPool.c                                        *
*  Author              :  Arunkumar C                                         *
*                                                                             *
*  Originated          :  Monday, Sep 05, 2005                                *
*                                                                             *
*  Description         :  Interface to deal with EPG Resource Pool            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.5  $$Author:   latishg  $$Date:   Nov 17 2006 18:26:02  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"

#ifdef FEATURE_GIRGIT_1_0

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"
#include "apiofs.h"

/* AppEngine specific headers */
#include "respool.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natrespool.h"
#include "natutil.h"
#include "nds_comm.h"
#include "applog.h"
#define EPGE_DBG(params)

static NatEnv *gEnv = NULLVAL;
void com_nds_core_epg_ResPool_shutdown(void);

static jobject   ResPoolEventCallbackObj = 0;
static NAT_METHOD ResPoolEventCallbackMeth = NULLVAL;

static void NotifyJava_ResPoolEvent(UBYTE resp_type, STATUS status, ULONG obj_id)
{
    if(ResPoolEventCallbackMeth != NULLVAL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, ResPoolEventCallbackMeth, ResPoolEventCallbackObj, 0x04, 3, (jbyte)resp_type,  (jshort)status, (jobject)obj_id);
    }
}

void com_nds_core_epg_ResPool_shutdown(void)
{
    ResPoolEventCallbackObj = 0;
    ResPoolEventCallbackMeth= NULLVAL;
	gEnv = NULL;
}

NATEXPORT void NATCALL NATRESPOOL_natSetResourcePoolListenerHandlerCallback(NatEnv *env, jclass thisClass, jobject jObjectListener)
{
   	int meth_index  =0;
	NAT_CLASSREF clsp = NULLVAL;

    if (jObjectListener == 0)
    {
        ENGAPIResourcePoolRegisterResourcePoolEventHandler(NULL);
        if(ResPoolEventCallbackObj != 0)
        {
			NAT_CLEAR_PERSIST_OBJECT(env, ResPoolEventCallbackObj);
        }
        ResPoolEventCallbackMeth    = NULLVAL;
        ResPoolEventCallbackObj     = 0;
    }
    else
    {
	    clsp = NAT_GET_OBJCLASSREF(env, jObjectListener);
		if(clsp != NULLVAL)
		{
	        ResPoolEventCallbackObj     = jObjectListener;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			ResPoolEventCallbackMeth    =  NAT_GET_METHOD(env, clsp, meth_index, "loadRequestNotificationEvent", "(BSLjava/lang/Object;)V");
	 		if(ResPoolEventCallbackObj != (jobject)0)
			{
				ResPoolEventCallbackObj = NAT_SET_PERSIST_OBJECT(env, ResPoolEventCallbackObj);
			}
			gEnv = env;
	        ENGAPIResourcePoolRegisterResourcePoolEventHandler(NotifyJava_ResPoolEvent);
		}
		else
		{
			EPGE_DBG(("NATRESPOOL_natSetResourcePoolListenerHandlerCallback: Failed to set the call back"));
		}
    }
}


NATEXPORT jint NATCALL NATRESPOOL_natLoadFlashResource(NatEnv *env, jclass thisClass,jbyte jResPoolType, jstring jResPoolFileName, jbyte linkType)
{
    jint        jRet            = JNI_ERROR;
    STATUS      status          = FALSE;
    UBYTE       file_name[MAX_RES_FILE_NAME_LEN]  = {0};

    JavaStringToCUBYTEArray(env, jResPoolFileName, (UBYTE *)file_name, MAX_RES_FILE_NAME_LEN-1);
    status = ENGAPIResourcePoolLoadFLASHResource((UBYTE)jResPoolType, file_name, linkType);
    if(status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}


NATEXPORT jint NATCALL NATRESPOOL_natLoadFromNetwork(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jResourceLocation, jbyte jResourceType, jstring jResourceFileName, jobject jListener, jbyte jLinkType)
{
    jint        jRet            = JNI_ERROR;
    STATUS      status          = FALSE;
    UBYTE       file_name[MAX_DSMCC_URL_LEN]  = {0};

    JavaStringToCUBYTEArray(env, jResourceFileName, (UBYTE *)file_name, MAX_DSMCC_URL_LEN-1);
    status = ENGAPIResourcePoolLoadFromNetwork(jGirgitAction, jResourceLocation, (UBYTE)jResourceType, file_name, (ULONG)jListener, jLinkType);
    if(status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATRESPOOL_natLoadFromPersistentStore(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jResourceLocation, jbyte jResourceType, jstring jResourceFileName, jbyte jLinkType)
{
    jint            jRet        = JNI_ERROR;
    STATUS        status    = ERROR;
    UBYTE          file_name[MAX_RES_FILE_NAME_LEN]  = {0};

    JavaStringToCUBYTEArray(env, jResourceFileName, (UBYTE *)file_name, MAX_RES_FILE_NAME_LEN-1);
    status = ENGAPIResourcePoolLoadFromPersistentStore(jGirgitAction, jResourceLocation, (UBYTE)jResourceType, file_name, jLinkType);
    if(status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jboolean NATCALL NATRESPOOL_natSaveToPersistentStore(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jResourceLocation, jbyte jResourceType, jstring jResourceFileName, jbyte jLinkType)
{
    BOOLEAN     ret              = FALSE;
    UBYTE       file_name[MAX_RES_FILE_NAME_LEN]    = {0};

    JavaStringToCUBYTEArray(env, jResourceFileName, (UBYTE *)file_name, MAX_RES_FILE_NAME_LEN-1);
    ret = ENGAPIResourcePoolSaveToPersistentStore(jGirgitAction, jResourceLocation, (UBYTE)jResourceType, file_name, jLinkType);

    return (jboolean)ret;
}

NATEXPORT jbyteArray NATCALL NATRESPOOL_natGetResourceDataFromID(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jResPoolLocation, jbyte jResPoolType, jint jResourceID, jbyte linkType)
{
        STATUS        status	= ERROR;
    jbyteArray  jResourceDataArray  = 0;
    ULONG       resource_size       = 0;
    UBYTE       *resource_data      = NULL;

        status = ENGAPIResourcePoolGetResourceData(jGirgitAction, (UBYTE)jResPoolType, (UBYTE)jResPoolLocation, (ULONG)jResourceID,
                                      &resource_data, &resource_size, linkType);
        if(resource_data != NULL)
        {
            if(status == OK)
            {
                jResourceDataArray = JavaByteArrayFromCDataArray(env, resource_data, resource_size);
            }
            if(((jResPoolType == ID_IMAGES) && (jResourceID == FULL_RES_DATA_ID || jResourceID == RESOURCE_ID_ALL_IMAGES)) ||
            	((jResPoolType == ID_ANIMATION_MAP) && (jResourceID == FULL_RES_DATA_ID))
            	)
            {
                APIFree(resource_data);
                resource_data = NULL;
            }
        }

    return jResourceDataArray;
}

NATEXPORT jint NATCALL NATRESPOOL_natGetResourceVersion(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jVersionType, jbyte jResPoolType)
{
    jint jRet = JNI_ERROR;
    STATUS status = ENGAPIResourcePoolGetResourceVersion(jGirgitAction, jVersionType, (UBYTE)jResPoolType, (ULONG*)&jRet);
    if(status != OK)
    {
        jRet = JNI_ERROR;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATRESPOOL_natFreeResourceCache(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jResPoolLocation, jbyte jResPoolType, jbyte linkType)
{
    jint    jRet    = JNI_ERROR;
    STATUS  status  = ERROR;

    status = ENGAPIResourcePoolFreeResourceCache(jGirgitAction, (UBYTE)jResPoolLocation, (UBYTE)jResPoolType, linkType);

    if(status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATRESPOOL_natIsResourceLoaded(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jResPoolLocation, jbyte jlinkType)
{
    jint jLoadedResourcesBitMask = 0;
    jLoadedResourcesBitMask = ENGAPIResourcePoolIsResourceLoaded(jGirgitAction, (UBYTE)jResPoolLocation, (UBYTE)jlinkType);

    return jLoadedResourcesBitMask;
}

NATEXPORT void NATCALL NATRESPOOL_natSetLinkType(NatEnv *env, jclass thisClass, jbyte jLinkType)
{
    ENGAPIResourcePoolSetLinkType(jLinkType);
}


NATEXPORT jbyteArray NATCALL NATRESPOOL_natGetResourceDataFromIDOffset(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jResPoolLocation, jbyte jResPoolType, jint jResourceID, jbyte linkType, jint offSet, jint size)
{
    jbyteArray  jResourceDataArray  = 0;
    ULONG       resource_size       = 0;

    UBYTE       *resource_data      = NULL;


    ENGAPIResourcePoolGetResourceDataOffset(jGirgitAction, (UBYTE)jResPoolType, (UBYTE)jResPoolLocation, (ULONG)jResourceID,
                                            &resource_data, &resource_size, linkType, offSet, size);

    if(resource_data != NULL)
    {
        jResourceDataArray = JavaByteArrayFromCDataArray(env, resource_data, resource_size);
    }

    return jResourceDataArray;
}

NATEXPORT jint NATCALL NATRESPOOL_natSetStringLanguageType(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jbyte jLangType, jbyte jUpdate)
{
    jint jRet = JNI_ERROR;

    if (ENGAPIResourcePoolSetStringLanguageType(jGirgitAction, (UBYTE)jLangType, (UBYTE)jUpdate)== OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jstring NATCALL NATRESPOOL_natGetStringResource(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jint jResourceID)
{
    jstring strResource = 0;
    UBYTE *resource_data = NULL;
    ULONG  resource_size       = 0;
    ENGAPIResourcePoolGetStringResource(jGirgitAction, (ULONG) jResourceID, &resource_data, &resource_size);
    if(resource_data != NULL)
    {
        strResource = JavaStringFromCDataArray(env, resource_data, resource_size);
    }
    return strResource;
}

NATEXPORT jint NATCALL NATRESPOOL_natDeleteFromFFS(NatEnv *env, jclass thisClass, jstring jResPoolFileName)
{
    jint        jRet                                    = JNI_ERROR;
    STATUS      status                                  = ERROR;
    UBYTE       file_name[MAX_RES_FILE_NAME_LEN]    = {0};

    JavaStringToCUBYTEArray(env, jResPoolFileName, (UBYTE *)file_name, MAX_RES_FILE_NAME_LEN-1);

    status  = ENGAPIResourcePoolDeleteFromFFS(file_name);
    if(status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jbyte NATCALL NATRESPOOL_natGetNumberOfResourceFiles(NatEnv *env, jclass thisClass, jbyte jGirgitAction)
{
    BYTE num_files = 0;
    BYTE resp_type = ID_SCREENS;
    ULONG loaded_resources_mask = 0;

    loaded_resources_mask = ENGAPIResourcePoolIsResourceLoaded(jGirgitAction, DSMCC, LINK_TYPE_BASE);
    while(resp_type < ID_SCREENS_LINK)
    {
        if(loaded_resources_mask & (1 << (resp_type-1)))
        {
            num_files += ENGAPIResourcePoolGetNumResourceFiles(jGirgitAction, (UBYTE)resp_type);
        }
        resp_type++;
    }
    return (jbyte)num_files;
}

NATEXPORT void NATCALL NATRESPOOL_natGetResourceFileNames(NatEnv *env, jclass thisClass, jbyte jGirgitAction, jobjectArray jObjArray)
{
    jstring     jTempString            = 0;
    UBYTE   *file_name = NULL;
    BYTE    resp_type = ID_SCREENS;
    BYTE    num_files       = 0,i = 0,j = 0;
    BYTE    splitCount = 0;
    ULONG loaded_resources_mask = 0;

    loaded_resources_mask = ENGAPIResourcePoolIsResourceLoaded(jGirgitAction, DSMCC, LINK_TYPE_BASE);
    /* Get the file names of all loaded resources */
    while(resp_type < ID_SCREENS_LINK)
    {
        if(loaded_resources_mask & (1 << (resp_type-1)))
        {
            /*Get number of split files*/
            splitCount = ENGAPIResourcePoolGetNumResourceFiles(jGirgitAction, (UBYTE)resp_type);
            /*Allocate memory to file_name depending on number of split files*/
            file_name =(UBYTE *)APIMalloc(splitCount * MAX_RES_FILE_NAME_LEN * sizeof(UBYTE));
            if(file_name != NULL)
            {
                ENGAPIResourcePoolGetResourceFileNames(jGirgitAction, (UBYTE)resp_type, file_name, &num_files);
                for(j = 0; j < num_files; j++)
                {
                    jTempString = JavaStringFromCByteArray(env, (file_name + (j *MAX_RES_FILE_NAME_LEN)));
                	NAT_SET_OBJECTARRAY_ELEMENT(env, jObjArray, i+j, jTempString);
                }
                i += num_files;
                APIFree(file_name);
                file_name = NULL;
            }
        }
        resp_type++;
    }
}

NATEXPORT jint NATCALL NATRESPOOL_natGetLinkType(NatEnv *env, jclass thisClass)
{
    jint    jLinkType       = 0;

    jLinkType   = (jint)ENGAPIResourcePoolGetLinkType();

    return jLinkType;
}

NATEXPORT void NATCALL NATRESPOOL_natAbortLoadFromNetwork(NatEnv *env, jclass thisClass, jbyte jGirgitAction)
{
    ENGAPIResourcePoolAbortLoadFromNetwork(jGirgitAction);
}

NATEXPORT jint NATCALL NATRESPOOL_natReLoad(NatEnv *env, jclass thisClass, jbyte jGirgitAction)
{
	jint			jRet		= JNI_ERROR;
	STATUS		status	= ERROR;

	status = ENGAPIResourcePoolReLoad((BYTE)jGirgitAction);

	if(status == OK)
	{
		jRet = JNI_OK;
	}
	else if(status == ILLEGAL_PARAMETER)
	{
		jRet = JNI_PARAM_ERROR;
	}

	return jRet;
}


#endif /* FEATURE_GIRGIT_1_0 */

