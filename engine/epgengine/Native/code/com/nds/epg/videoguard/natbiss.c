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
*  Task/Module Name    :  Native part of CA Module                            *
*  File Name           :  natBISS.c		                                      *
*  Author              :    Baskar. A			                                  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   baskara  $$Date:   Aug 20 2007 15:26:24  $	  *
*                                                                             *
******************************************************************************/
#ifdef STBS
/* System common headers */
#include <string.h>				/* To remove error C2183: translation unit is empty */
#endif

#ifdef FEATURE_BISS
/* System common headers */
#include "string.h"
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xtvtypes.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_cmm.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"

#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "psclite_nvram.h"
#include "storage_api.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "nds_comm.h"
#include "natbiss.h"
#include "natlocator.h"
#include "natutil.h"


#include "biss.h"

static NatEnv * gEnv;
/* BISS Status callback members */
static jobject	 BISSStatusCallbackObj	= 0;
static NAT_METHOD BISSStatusCallbackMeth = NULLVAL;

static STATUS SerializeBISSConfigList(NatEnv* env, BISS_CONFIG_LIST *biss_config_list,jobjectArray jBissConfigList)
{
    STATUS status = ERROR;
    USHORT biss_index = 0;
    jobject jObjBissConfig = 0;
    JNI_BISS_CONFIG_IMPL_REF jni_biss_config = NULLVAL;
    jstring jTempBissWord = 0;

    for (biss_index = 0; (biss_index < biss_config_list->list_size); biss_index++)
    {
        jObjBissConfig = NAT_GET_OBJECTARRAY_ELEMENT(env, jBissConfigList, biss_index);
        if(0 != jObjBissConfig)
        {
            jni_biss_config = (JNI_BISS_CONFIG_IMPL_REF)NAT_GET_OBJREF(env, jObjBissConfig);
            if (jni_biss_config != NULLVAL)
            {
                status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env,jni_biss_config,
                    jLocator,"Lcom/nds/epg/videoguard/biss/BISSConfig;"), &(biss_config_list->biss_config[biss_index].locator));
                NAT_SET_INT(env, jni_biss_config, jBissKeyType, biss_config_list->biss_config[biss_index].biss_key_type);

                jTempBissWord = JavaByteArrayFromCDataArray(env, (UBYTE*)(biss_config_list->biss_config[biss_index].biss_word),
                                EPGE_NV_MAX_BISS_WORD_LENGTH);
                jni_biss_config = (JNI_BISS_CONFIG_IMPL_REF)NAT_GET_OBJREF(env, jObjBissConfig);
                if (jni_biss_config != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_biss_config, jBissWord, "[B", jTempBissWord);
                }
            }
        }
    }
    return status;
}

STATUS NATBISS_DeSerialiseBissFilter(_in_ NatEnv* env,BISS_CONFIG_FILTER *biss_filter, jobject jBissFilter)
{
    STATUS status = ERROR;
    JNI_BISS_CONFIG_FILTER_REF jni_biss_filter = NULLVAL;

    if  ((NULL != biss_filter) && (0 != jBissFilter))
    {
        jni_biss_filter = (JNI_BISS_CONFIG_FILTER_REF)NAT_GET_OBJREF(env, jBissFilter);
        if (NULLVAL != jni_biss_filter)
        {
            biss_filter->key_type_filter_mask = NAT_GET_INT(env,jni_biss_filter,filterMask);
            status = OK;
        }
    }
    return status;
}

void
    NotifyJava_BISSStatus(USHORT status);

/* BISS module shutdown function, it will be called from platform shutdown */
void
    com_nds_core_epg_biss_shutdown(void)
    {
        BISSStatusCallbackMeth    = NULLVAL;
        BISSStatusCallbackObj     = 0;
	gEnv = NULL;
		ENGAPIBISSRegisterBISSStatusHandler(NULL);
    }

/* callback function for the CA status change */
void
    NotifyJava_BISSStatus(USHORT status)
    {

        if (BISSStatusCallbackMeth != NULLVAL)
        {
	 		CALL_VOID_METHOD_NPARAMS(gEnv, BISSStatusCallbackMeth, BISSStatusCallbackObj, 0, 1, (jint)status);
        }
    }

/* Register a callback for BISS Messages */
NATEXPORT void NATCALL NATBISS_natSetBISSStatusCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
	{
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;
		if ((env == NULL) || (callbackObject == 0))
		{
			ENGAPIBISSRegisterBISSStatusHandler(NULL);
			if(BISSStatusCallbackObj != 0)
       		{
			NAT_CLEAR_PERSIST_OBJECT(env, BISSStatusCallbackObj);
			}
		BISSStatusCallbackMeth	  = NULLVAL;
		BISSStatusCallbackObj	  = 0;
		}
		else
		{
		clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULL)
		{
			BISSStatusCallbackObj	= callbackObject;
			#ifndef FEATURE_STANDARD_JNI
				meth_index = clsp->first_method_index;
			#endif
			BISSStatusCallbackMeth	= NAT_GET_METHOD(env, clsp, meth_index, "event", "(I)V");
			if(BISSStatusCallbackObj != (jobject)0)
			{
				BISSStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, BISSStatusCallbackObj);
			}
			gEnv = env;
			ENGAPIBISSRegisterBISSStatusHandler(NotifyJava_BISSStatus);
		}
	}
}

/* Get the size of the biss service list */
NATEXPORT jint NATCALL NATBISS_natGetBISSConfigListSize(NatEnv *env, jclass thisClass, jobject jBissFilter)
{
    STATUS status = ERROR;
    USHORT list_size = 0;
    BISS_CONFIG_FILTER biss_filter = {0};

    if (0 != jBissFilter)
    {
        status = NATBISS_DeSerialiseBissFilter(env, &biss_filter,jBissFilter);
        if (OK == status)
        {
            status = ENGAPIBISSGetListSize(&list_size,&biss_filter);
        }
    }

    return ((status == OK) ? list_size : JNI_ERROR);
}

NATEXPORT jint NATCALL NATBISS_natGetBISSConfigList( NatEnv *env,
    jclass thisClass, jobjectArray jBissConfigList,jobject jBissFilter)
{
    STATUS status = ERROR;
    BISS_CONFIG_LIST biss_config_list = {0};
    BISS_CONFIG_FILTER biss_filter = {0};
    USHORT list_size = 0;

    if  ((jBissConfigList != 0) && (jBissFilter != 0))
    {
        status = NATBISS_DeSerialiseBissFilter(env,&biss_filter,jBissFilter);
        if (OK == status)
        {
            biss_config_list.biss_filter.key_type_filter_mask = biss_filter.key_type_filter_mask;
            list_size = NAT_GET_ARRAY_LEN(env, jBissConfigList);
            biss_config_list.biss_config = (BISS_CONFIG_DATA*)APIMalloc(list_size * sizeof (BISS_CONFIG_DATA));
            if (biss_config_list.biss_config != NULL)
            {
                biss_config_list.list_size = list_size;
                status = ENGAPIBISSGetList(&biss_config_list);
                if (status == OK)
                {
                    status = SerializeBISSConfigList(env, &biss_config_list , jBissConfigList);
                }
                APIFree(biss_config_list.biss_config);
            }
            else
            {
                status = ERROR;
            }
        }
    }
    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATBISS_natGetBISSStatus(NatEnv *env,jclass thisClass)
{
    jint jBissStatus = JNI_BISS_STATUS_NONE;

    BISS_SERVICE_INFO *biss_srv_info = NULL;

    biss_srv_info = ENGAPIGetBISSServiceInfo();

    if ((NULL != biss_srv_info) && (biss_srv_info->is_decoding_biss_service == TRUE))
    {
        jBissStatus = (jint)biss_srv_info->biss_status;
    }

    return jBissStatus;
}

#endif /* FEATURE_BISS */

