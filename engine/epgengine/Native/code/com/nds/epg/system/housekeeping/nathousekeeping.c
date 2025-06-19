

/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/

/*  System common headers  */
#include "type.h"

#ifdef FEATURE_HOUSEKEEPING

#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apimodem.h"
#include "apidld.h"
#include "apisvm.h"
#include "apicontext.h"
#include "apidld.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"
#include "housekeeping.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "nat.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natutil.h"
#include "nathousekeeping.h"


/* Header for setting default HourGlass */
/*For Logger*/
#include "applog.h"
static NatEnv * gEnv = NULLVAL;

void
    com_nds_core_epg_system_housekeeping_shutdown(void);

static jobject   f_HouseKeepingCallbackObj = 0;
static NAT_METHOD f_HouseKeepingCallbackMeth = NULLVAL;
static jobject   f_HouseKeepingStatusCallbackObj = 0;
static NAT_METHOD f_HouseKeepingStatusCallbackMeth = NULLVAL;


static void
    NotifyJava_HouseKeepingStateHandler(HOUSE_KEEPING_STATE state);
static void
    NotifyJava_HouseKeepingActivityHandler(USHORT activity, ACTIVITY_STATE activity_state );

void com_nds_core_epg_system_housekeeping_shutdown( )
{
   f_HouseKeepingCallbackObj = 0;
   f_HouseKeepingCallbackMeth = NULLVAL;

   ENGAPIHouseKeepingRegisterCallbackHandler(NULL);

   f_HouseKeepingStatusCallbackObj = 0;
   f_HouseKeepingStatusCallbackMeth = NULLVAL;
   gEnv = NULL;
   ENGAPIHouseKeepingRegisterStatusCallbackHandler(NULL);

}

jint NATHK_natStartActivity(NatEnv* env, jclass cls, jint activityId)
{
    STATUS  status      = ERROR;
    jint         jRet          = JNI_ERROR;

    status = ENGAPIHouseKeepingStartActivity((ULONG)activityId);
    if(status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

jint NATHK_natCancelActivity(NatEnv* env, jclass cls, jint activityId)
{
    STATUS  status      = ERROR;
    jint         jRet          = JNI_ERROR;

    status = ENGAPIHouseKeepingCancelActivity((ULONG) activityId);
    if(status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

jint NATHK_natFinishActivity(NatEnv* env, jclass cls, jint activityId)
{
    STATUS  status      = ERROR;
    jint         jRet          = JNI_ERROR;

    status = ENGAPIHouseKeepingFinishActivity((ULONG) activityId);
    if(status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

void NATHK_natCancelAllActivities(NatEnv* env, jclass cls)
{
    ENGAPIHouseKeepingCancelAllActivities();
}

jint NATHK_natGetCurrentState(NatEnv* env, jclass cls, jint activityId)
{
    STATUS  status      = ERROR;
    jint         jRet          = JNI_ERROR;
    ACTIVITY_STATE activity_state = ACTIVITY_INVALID;

    status = ENGAPIHouseKeepingGetCurrentState((ULONG) activityId, &activity_state);
    if(status == OK)
    {
        jRet = (jint)activity_state;
    }
    return jRet;
}

void  NATHK_natSetHouseKeepingStatusCallback(NatEnv* env, jclass cls, jobject jObjHKHandler)
{
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;
    if((env == 0)||(jObjHKHandler == 0))
    {
        ENGAPIHouseKeepingRegisterStatusCallbackHandler(NULL);
        if(f_HouseKeepingStatusCallbackObj != 0)
        {
			NAT_CLEAR_PERSIST_OBJECT(env, f_HouseKeepingStatusCallbackObj);
        }
        f_HouseKeepingStatusCallbackObj = 0;
		f_HouseKeepingStatusCallbackMeth = NULLVAL;
    }
    else
    {
		clsp = NAT_GET_OBJCLASSREF(env, jObjHKHandler);
		if(clsp != NULLVAL)
		{
	        f_HouseKeepingStatusCallbackObj = jObjHKHandler;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			f_HouseKeepingStatusCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "stateNotification", "(I)V");
			if(f_HouseKeepingStatusCallbackObj != (jobject)0)
			{
				f_HouseKeepingStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_HouseKeepingStatusCallbackObj);
			}
			gEnv = env;
	        ENGAPIHouseKeepingRegisterStatusCallbackHandler(NotifyJava_HouseKeepingStateHandler);
		}

    }
}

static void NotifyJava_HouseKeepingStateHandler(HOUSE_KEEPING_STATE state)
{
    if (f_HouseKeepingStatusCallbackMeth != NULLVAL)
    {
		CALL_VOID_METHOD_NPARAMS(gEnv, f_HouseKeepingStatusCallbackMeth, f_HouseKeepingStatusCallbackObj, 0, 1,(jint)state);
    }
}

void  NATHK_natSetHouseKeepingActivityCallback(NatEnv* env, jclass cls, jobject jObjActivityHandler)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;
    if((env == 0)||(jObjActivityHandler == 0))
    {
        ENGAPIHouseKeepingRegisterCallbackHandler(NULL);
        if(f_HouseKeepingCallbackObj != 0)
        {
		NAT_CLEAR_PERSIST_OBJECT(env, f_HouseKeepingCallbackObj);
        }
        f_HouseKeepingCallbackObj  					= 0;
        f_HouseKeepingCallbackMeth 				    = NULLVAL;
    }
    else
    {
	 clsp = NAT_GET_OBJCLASSREF(env, jObjActivityHandler);
	 if(clsp != NULL)
	 {
        f_HouseKeepingCallbackObj	= jObjActivityHandler;
#ifndef FEATURE_STANDARD_JNI
		 meth_index =  clsp->first_method_index;
#endif
		 f_HouseKeepingCallbackMeth	=NAT_GET_METHOD(env, clsp, meth_index, "activityNotification", "(II)V");
		 if(f_HouseKeepingCallbackObj != (jobject)0)
		 {
			f_HouseKeepingCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_HouseKeepingCallbackObj);
		 }
		 gEnv = env;
        ENGAPIHouseKeepingRegisterCallbackHandler(NotifyJava_HouseKeepingActivityHandler);
    }
}
}
static void NotifyJava_HouseKeepingActivityHandler(USHORT activity, ACTIVITY_STATE activity_state)
{
     if (f_HouseKeepingCallbackMeth != NULLVAL)
    {
  		CALL_VOID_METHOD_NPARAMS(gEnv, f_HouseKeepingCallbackMeth, f_HouseKeepingCallbackObj, 0, 2,(jint)activity,  (jint)activity_state);
    }
}

#endif /* FEATURE_HOUSEKEEPING*/


