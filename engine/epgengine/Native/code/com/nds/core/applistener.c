/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Microchai VM                                        *
*  Task/Module Name    :  Application Signing Listener                        *
*  File Name           :  applistener.c                                       *
*  Author              :  Vinod Mishra                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Application Signing native listener interface		  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   Vinodm  $$Date:   April 29 2008 15:56:06  $  *
*                                                                             *
******************************************************************************/
#include <string.h>

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apievent.h"

#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "natdata.h"
#include "nat.h"
#include "com_nds.h"
#include "nds_comm.h"
#ifndef FEATURE_STANDARD_JNI
#include "mch_intf.h"
#endif
#include "applog.h"



static jobject app_call_back_obj = 0;

static NAT_METHOD method = NULLVAL; //<<STD JNI>>
static NatEnv *gEnv = NULL;


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPLISTNR_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


NATEXPORT void NATCALL Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack(NatEnv *env , jclass thisClass, jobject callbackObj)
{
	int meth_index= 0;
	NAT_CLASSREF clsp = NULLVAL;

    EPGE_ENTRY_DBG(("ApplicationSigning_setAppSignStatusCallBack"));

    if(callbackObj != 0)
    {
        /* Register the callback object */
		clsp = NAT_GET_OBJCLASSREF(env, callbackObj);
		if(clsp != NULLVAL)
		{
	        app_call_back_obj = callbackObj;
			gEnv = env;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			method = NAT_GET_METHOD(env, clsp, meth_index, "AppSignStatusNotification", "(I)V");
		}
		else
		{
			EPGE_DBG(("Java_com_nds_core_ApplicationSigning_setAppSignStatusCallBack: Call back will fail as the Class pointer is NULL"));
		}
    }
    else
    {
        /* Un-register the callback object */
        app_call_back_obj = 0;
        method = NULLVAL;
    }

    EPGE_EXIT_DBG(("ApplicationSigning_setAppSignStatusCallBack"));
}

static void DispatchAppStatus(int n1, NAT_METHOD callbackMeth, jobject callbackObj)
{
    /*i32 ret;*//*JNI stand*/
    EPGE_ENTRY_DBG(("DispatchAppStatus"));

    if ( callbackMeth != NULLVAL && callbackObj != 0 )
    	{
		CALL_VOID_METHOD_NPARAMS(gEnv, callbackMeth, callbackObj, 0, 1, n1);
    	}

    EPGE_EXIT_DBG(("DispatchAppStatus"));
}


STATUS Microchai_TriggerApp_HashFileInvalid(ULONG identifier, void *error_code)
{
    EPGE_ENTRY_DBG(("Microchai_TriggerApp_HashFileInvalid"));

    DispatchAppStatus( *(int *) error_code,method,app_call_back_obj);
    EPGE_EXIT_DBG(("Microchai_TriggerApp_HashFileInvalid"));

    return OK;
}
