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
*  Task/Module Name    :  Native part of System Module                        *
*  File Name           :  Natdata2IRD.c                                         *
*  Author              :  Rajesh Jain                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.25  $$Author:   rajeshj  $$Date:   Jun 26 2007 14:31:24  $ *
*                                                                             *
******************************************************************************/

/*  System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"

#include "apisvm.h"
#include "apisienq.h"

#include "locator.h"
#include "apicontext.h"

/* AppEngine specific headers */
#include "data2ird.h"
#include "forcetune.h"
#include "applog.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "nat.h"
#include "natutil.h"
#include "natlocator.h"
#include "natsystem.h"
#include "natdata2ird.h"

#define EPGE_DBG(params)


/* data2IRD callback members */
static jobject   f_Data2IRDCallbackObj    = 0;
static NAT_METHOD f_Data2IRDCallbackMeth   = NULLVAL;
static NatEnv *f_Data2IRDenv = NULL;

extern void
    NotifyJava_Data2IRD(UBYTE action_item);
extern void
    com_nds_core_epg_system_data2ird_shutdown(void);


   /* callback function for the Force Tuning */
void NotifyJava_Data2IRD(UBYTE action_item)
{
    switch(action_item)
    {
        case DATA2IRD_NCP_FORCE_TUNE:
        case DATA2IRD_DU:
        case DATA2IRD_STB_RESET_REQUEST:
        case DATA2IRD_AUTOFAV_CONFIG_UPDATE:
        case DATA2IRD_OSD_LANGUAGE_UPDATE:
        case DATA2IRD_EPG_DATA_UPDATE:
        case DATA2IRD_EPG_DISK_FORMAT_REQUEST:
        case DATA2IRD_EPG_FACTORY_RESET_REQUEST:
             if ( f_Data2IRDCallbackMeth != NULLVAL)
             {
                 /*ret = CallVoidMethod(f_Data2IRDCallbackMeth,
                                         f_Data2IRDCallbackObj,
                                         0,
                                              1,
                                              (jbyte)action_item
                                             );
                 CheckCallVoidMethodReturn(ret);*/
                 CALL_VOID_METHOD_NPARAMS(f_Data2IRDenv,
                                           f_Data2IRDCallbackMeth,
                                           f_Data2IRDCallbackObj,
                                           0,    /* refs mask */
                                           1,
                                           (jbyte)action_item);
             }
           break;
        default:
            break;
    }
}
void
    com_nds_core_epg_system_data2ird_shutdown( void )
    {
        f_Data2IRDCallbackObj    = 0;
        f_Data2IRDCallbackMeth   = NULLVAL;
        ENGAPISystemRegisterData2IRDHandler(NULL);
        f_Data2IRDenv = NULL;
    }


NATEXPORT void NATCALL NATDATA2IRD_natSetData2IRDCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (callbackObject == 0))
        {
            ENGAPISystemRegisterData2IRDHandler(NULL);
            /* ULive00795758 - Validate of callback object to avoid crash */
            if (f_Data2IRDCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_Data2IRDCallbackObj);
            }
            f_Data2IRDCallbackMeth    = NULLVAL;
            f_Data2IRDCallbackObj     = 0;
            f_Data2IRDenv = NULL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
			if(clsp != NULLVAL)
			{
	            f_Data2IRDCallbackObj   = callbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_Data2IRDCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "Data2IRD", "(B)V");
	            f_Data2IRDCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_Data2IRDCallbackObj);
	            f_Data2IRDenv = env;
	            ENGAPISystemRegisterData2IRDHandler(NotifyJava_Data2IRD);
			}
			else
			{
				EPGE_DBG(("NATDATA2IRD_natSetData2IRDCallback: Failed to set the call back as the Class pointer is NULL"));
			}
        }
    }

NATEXPORT jint NATCALL NATDATA2IRD_natGetForceTuneLocator(NatEnv *env,  jclass thisClass, jobject jObjServiceLocator)
    {
        LOCATOR service_loc = {0};
        STATUS status = ERROR;
        jint retval = JNI_ERROR;
        status = ENGForceTune_GetForceTuneLocator(&service_loc);
        if(status == OK)
        {
            retval = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjServiceLocator, &service_loc);
            /*Clear force tune service locator*/
            ENGForceTune_ClearForceTuneLocator();
        }
        return retval;
    }
NATEXPORT jint NATCALL NATDATA2IRD_natGetData2IRDInfo(NatEnv *env, jclass thisClass, jobject data2IRDInfo)
    {
        LOCATOR serv_loc = {0};
        STATUS status = ERROR;
        jint retval = JNI_ERROR;
        JNI_DATA2IRD_INFO_REF jni_data2IRDInfo = NULLVAL;

        jni_data2IRDInfo = (JNI_DATA2IRD_INFO_REF)NAT_GET_OBJREF(env, data2IRDInfo);
        if(jni_data2IRDInfo != NULLVAL)
        {
            switch(NAT_GET_BYTE(env, jni_data2IRDInfo, actionType))
            {
                case DATA2IRD_NCP_FORCE_TUNE:
                    status = ENGForceTune_GetForceTuneLocator(&serv_loc);
                    /*status |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jni_data2IRDInfo->serv_loc, &serv_loc); */
                    status |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env, jni_data2IRDInfo, servLocator, "Lcom/nds/epg/si/service/ServiceLocator;"), &serv_loc);
                    break;
                case DATA2IRD_DU:
                    break;
                case DATA2IRD_STB_RESET_REQUEST:
				case DATA2IRD_AUTOFAV_CONFIG_UPDATE:
                    break;

                default:
                    break;
            }
        }
        if(status == OK)
        {
            retval =JNI_OK;
        }

		return retval;
	}

NATEXPORT jboolean NATDATA2IRD_natIsDisplayLanguageChanged(NatEnv *env, jclass thisClass)
{
    jboolean is_language_changed = FALSE;

    if (env != NULL)
    {
        is_language_changed = (jboolean) ENGAPIData2IRDIsDisplayLanguageChanged();
    }

    return is_language_changed;
}

NATEXPORT jint NATCALL NATDATA2IRD_natGetEPGDataListSize(_in_ NatEnv *env,_in_ jclass thisClass)
{
    return NATDATA2IRD_natGetData2IRDEPGDataListSize(env, thisClass);
}

NATEXPORT jint NATDATA2IRD_natGetEPGDataPayload(_in_ NatEnv *env, _in_ jclass thisClass,
                    _in_out_ jobjectArray jActionTypeArray, _in_out_ jobjectArray jEpgDataArray,_in_ jint jSize)
{
    return NATDATA2IRD_natGetData2IRDEPGDataPayload(env, thisClass, jActionTypeArray, jEpgDataArray, jSize);
}

NATEXPORT jint NATCALL NATDATA2IRD_natGetData2IRDEPGDataListSize(_in_ NatEnv *env,_in_ jclass thisClass)
{
    USHORT list_size = 0;

    list_size =  ENGAPIData2IrdGetEpgDataListSize();
    EPGE_DBG(("NATDATA2IRD_natGetData2IRDEPGDataListSize: size: %d ",list_size));

    return (jint)list_size;
}

NATEXPORT jint NATDATA2IRD_natGetData2IRDEPGDataPayload(_in_ NatEnv *env, _in_ jclass thisClass,
                    _in_out_ jobjectArray jActionTypeArray, _in_out_ jobjectArray jEpgDataArray,_in_ jint jSize)
{
    STATUS status = NOT_OK;
    jint jRet = JNI_OK;
    NAT_INT_OBJREF jni_action_type = NULLVAL;
    jbyteArray jni_epg_data = 0;
    DATA2IRD_EPG_DATA *data2ird_epg_data = NULL;
    ULONG count = 0;

    if ((env == NULL) || (jActionTypeArray == 0) || (jEpgDataArray == 0) ||
        (jSize <= 0))
    {
        EPGE_DBG(("NATDATA2IRD_natGetData2IRDEPGDataPayload: Invalid args "));
        return JNI_ERROR;
    }

    for(count =0; count < jSize; count++)
    {
        status = ENGAPIData2IrdGetEpgDataPayload(&data2ird_epg_data);
        if(status != OK)
        {
            EPGE_DBG(("NATDATA2IRD_natGetData2IRDEPGDataPayload: ENGAPI_Data2IrdGetEpgDataPayload failed "));
            jRet = JNI_ERROR;
        }
        else
        {
            jni_action_type = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jActionTypeArray, count));
            if(jni_action_type != NULLVAL)
            {
                EPGE_DBG(("NATDATA2IRD_natGetData2IRDEPGDataPayload: comp action_type: %d", data2ird_epg_data->comp_action_type));
                NAT_SET_INT(env, jni_action_type, value, (jint)data2ird_epg_data->comp_action_type);
            }

            if(data2ird_epg_data->data_length > 0)
            {
                jni_epg_data =
                        JavaByteArrayFromCDataArray((void *)env, data2ird_epg_data->data,(ULONG)data2ird_epg_data->data_length);

                if(jni_epg_data != 0)
                {
                    NAT_SET_OBJECTARRAY_ELEMENT(env, jEpgDataArray, count, jni_epg_data);
                }
                else
                {
                    EPGE_DBG(("NATDATA2IRD_natGetData2IRDEPGDataPayload:JavaByteArrayFromCDataArray failed "));
                    jRet = JNI_ERROR;
                }
            }
        }
        (void)ENGAPIData2IrdFreeEpgDataPayload();
        if(jRet == JNI_ERROR)
        {
            break;
        }
    }

    return jRet;
}
