/******************************************************************************
*           Copyright (c) 2007		 : NDS - News Digital Systems
*
*           P R O P R I E T A R Y		 C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name         :  VMEngine
*  Task/Module Name     :
*  File Name            :  natswdwld.c
*  Author               :  Kalyanasundaram G
*  Originated           :
*
*  Description          :  Native part for software download Package of EPGE
*
*******************************************************************************/

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

#include "natdata.h"
#include "nat.h"
#include "mapkey.h"

#include "hdiusrio.h"
#include "apitype.h"
#include "apiinit.h"
#ifndef FEATURE_STANDARD_JNI
#include "mch_intf.h"
#endif
#include "apigui.h"
#include "apievent.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "com_nds.h"
#include "nds_comm.h"
#include "applog.h"
#include "natswdwld.h"


/* VMEngine specific headers */
#include "jni.h"
#include "natutil.h"
#include "nds_comm.h"

static NatEnv* gEnv = NULL;
static jobject f_SoftwareDownloadListenerCallbackObj = 0;
static NAT_METHOD f_SoftwareDownloadListenerCallbackMeth = NULLVAL;

NATEXPORT jint NATCALL NATSWDWLD_natInitiateSoftwareDownload(NatEnv* env,
        jclass thisClass, jint jdownloadType)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;

    status = APPMGRInvokeOperation(APPMGR_CB_SET_SW_DWLD_STATE,(void *)&jdownloadType);

    if (status != ERROR)
        jRet = JNI_OK;

    return jRet;
}

NATEXPORT jboolean NATCALL NATSWDWLD_natIsSoftwareDownloadAvailable(NatEnv* env,
    jclass thisClass)
{
    jboolean ret = NAT_FALSE;
    BOOLEAN flag = FALSE;
    STATUS status = ERROR;

    status = APPMGRInvokeOperation(APPMGR_CB_IS_SW_DWLD_INFO_PENDING,(void *)&flag);

    if (status == OK)
        ret = (jboolean)flag;

    return ret;
}

NATEXPORT jint NATCALL NATSWDWLD_natGetSoftwareDownloadEventType(NatEnv* env,
    jclass thisClass)
{
    jint jdownloadType = 0xFF;
    STATUS status = ERROR;
    USHORT download_type = 0;

    status = APPMGRInvokeOperation(APPMGR_CB_GET_SW_DWLD_INFO,(void *)&download_type);

    if (status == OK)
        jdownloadType = (jint)download_type;

    return jdownloadType;
}

static STATUS NotifyJava_SoftwareDownloadListenerHandler(USHORT download_type)
{
    /* make sure there are listeners */
    if (f_SoftwareDownloadListenerCallbackMeth != NULLVAL)
    {
        /* Call the callback method of the object registered earlier */

	CALL_VOID_METHOD_NPARAMS(gEnv, f_SoftwareDownloadListenerCallbackMeth,
								f_SoftwareDownloadListenerCallbackObj, 0,1,
								(jint)download_type);
    }

    return OK;
}

NATEXPORT void NATCALL NATSWDWLD_natSetSoftwareDownloadListenerCallback(NatEnv* env,
    jclass thisClass, jobject jObjCallbackObject)
{
	int meth_index= 0;
    if (jObjCallbackObject == 0)
    {
        if(f_SoftwareDownloadListenerCallbackObj != 0)
        {
			NAT_CLEAR_PERSIST_OBJECT(env, f_SoftwareDownloadListenerCallbackObj);
        }
		f_SoftwareDownloadListenerCallbackMeth = NULLVAL;
        f_SoftwareDownloadListenerCallbackObj  = 0;
        APPMGRInvokeOperation(APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK,(void *)NULL);
    }
    else
    {
		NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env,jObjCallbackObject);
		if(clsp != NULL)
		{
			f_SoftwareDownloadListenerCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			f_SoftwareDownloadListenerCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifySoftwareDownload", "(I)V");
			if(f_SoftwareDownloadListenerCallbackObj != (jobject)0)
			{
				f_SoftwareDownloadListenerCallbackObj =  NAT_SET_PERSIST_OBJECT(env, f_SoftwareDownloadListenerCallbackObj);
			}
			gEnv =env;
			APPMGRInvokeOperation(APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK,(void *)NotifyJava_SoftwareDownloadListenerHandler);
		}
		else
		{
			if(f_SoftwareDownloadListenerCallbackObj != 0)
			{
				NAT_CLEAR_PERSIST_OBJECT(env, f_SoftwareDownloadListenerCallbackObj);
			}

			f_SoftwareDownloadListenerCallbackMeth = NULLVAL;
			f_SoftwareDownloadListenerCallbackObj  = 0;
			APPMGRInvokeOperation(APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK,(void *)NULL);
		}
	}
}

