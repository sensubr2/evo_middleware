/******************************************************************************
*           Copyright (c) 2006       : CISCO                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of Gateway Module                       *
*  File Name           :  NatGateway.c                                        *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/*  System common headers  */
#include "type.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"

/* AppEngine specific headers */
#include "gateway.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"
#include "natdata.h"
#include "natgateway.h"

/**************************** Static Variables**********************/
static jobject      f_GatewayStatusCallbackObj              = 0;
static NAT_METHOD     f_GatewayCallbackMeth                 = NULLVAL;
static NatEnv* gEnv = NULL;


/**************************** Static Method*************************/
static STATUS NotifyJava_GatewayStatusHandler(_in_ USHORT status, _in_ USHORT reason)
{

    /* make sure there are listeners */
    if ( f_GatewayCallbackMeth != NULLVAL )
    {
        /* Call the callback method of the object registered earlier */
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                      f_GatewayCallbackMeth,
                                      f_GatewayStatusCallbackObj,
                                      0,    /* refs mask */
                                      2,
                                      status,
                                      reason);
    }

    return OK;
}


/*****************************External Method***********************/

NATEXPORT void NATCALL NATGATEWAY_natSetGatewayStatusCallback(NatEnv* env, jclass thisClass,
    jobject jObjGatewayStatusHandler)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;

    if( (env == NULL ) || (jObjGatewayStatusHandler == 0))
    {
        ENGAPIGatewayRegisterStatusHandler(NULL);
        if(f_GatewayStatusCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_GatewayStatusCallbackObj);
        }
        f_GatewayStatusCallbackObj = 0;
        f_GatewayCallbackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjGatewayStatusHandler);
        if(clsp != NULLVAL)
        {
            f_GatewayStatusCallbackObj = jObjGatewayStatusHandler;
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndx = clsp->first_method_index;
#endif
            f_GatewayCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyStatus", "(I)V");
            f_GatewayStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_GatewayStatusCallbackObj);
            gEnv = env;
            ENGAPIGatewayRegisterStatusHandler(NotifyJava_GatewayStatusHandler);
        }
    }
}

void com_nds_core_epg_gateway_shutdown(void)
{
    gEnv = NULL;
    f_GatewayStatusCallbackObj  = 0;
    f_GatewayCallbackMeth = NULLVAL;
    ENGAPIGatewayRegisterStatusHandler(NULL);
}


