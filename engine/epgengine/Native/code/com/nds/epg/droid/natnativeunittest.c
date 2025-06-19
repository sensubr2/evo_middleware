/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name           :  Droid support for native
*  Task/Module Name   :
*  File Name                : Natnativeuntitest.c
*  Author                    : Ashwin N
*  Originated               :
*
*  Description              :

******************************************************************************/

#include "type.h"
#include "apitype.h"
#include"api_cmm.h"
#ifndef FEATURE_STANDARD_JNI
#include "nat.h"
#include "vm_defs.h"
#endif
#include "natdata.h"
#include "jni.h"
#include "natutil.h"

#include "nativeunittest.h"
#include "natnativeunittest.h"
#include "applog.h"

/*  Test Case Status Listener callback */
static jobject      NativeTestCaseStatusCallbackObj   = 0;
static NAT_METHOD NativeTestCaseStatusCallbackMeth = NULLVAL;
NATEXPORT jint NATCALL NATNATIVEUNITTEST_natExecuteNativeTestCase(NatEnv* env, jclass thisClass, jint testcaseId, jobjectArray jObjectArray, jint jsize)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    DROID_PARAM *droid_param = NULL;
    NATIVE_PARAM_OBJREF obj_ptr = NULL;
    USHORT loop_index = 0;

    if(jObjectArray != 0 && jsize != 0)
    {
        droid_param = (DROID_PARAM*)APIMalloc( jsize * sizeof(DROID_PARAM));

        if(droid_param != NULL)
        {
           memset(droid_param, 0, jsize * sizeof(droid_param));

            for(loop_index = 0; loop_index < jsize; loop_index++)
            {
		      obj_ptr = (NATIVE_PARAM_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjectArray, loop_index));

                if (obj_ptr != NULL)
                {
                     JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, obj_ptr, name, "Ljava/lang/String;"), droid_param[loop_index].name, DROID_PARAM_MAX_STR_LEN);
                     droid_param[loop_index].type = (BYTE)NAT_GET_BYTE(env, obj_ptr, type);

                     if(droid_param[loop_index].type == PARAM_TYPE_INTEGER)
                     {
                        droid_param[loop_index].value.int_value = (ULONG)NAT_GET_LONG(env, obj_ptr, intValue);
                     }
                     else if(droid_param[loop_index].type == PARAM_TYPE_STRING)
                     {
                         JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, obj_ptr, stringValue, "Ljava/lang/String;"), droid_param[loop_index].value.str_value, DROID_PARAM_MAX_STR_LEN);
                     }
                }
            }
       }
    }

    status = ENGAPINativeUnitTest_ExecuteTestCase((ULONG)testcaseId, droid_param, (UBYTE) jsize);

    if(droid_param != NULL)
    {
        APIFree(droid_param);
        droid_param = NULL;
    }

    if(status == OK)
    {
        ret = JNI_OK;
    }
    else if(status != ERROR)
    {
        ret = status;
    }
    return ret;
}

NATEXPORT void NATCALL NATNATIVEUNITTEST_natStopNativeTestCase(NatEnv* env, jclass thisClass, jint testcaseId)
{
   ENGAPINativeUnitTest_StopTestCase((ULONG)testcaseId);

}

/* Called when Test Case Status needs to be notified to Java */
static void
    NotifyJava_NativeTestCaseStatus(ULONG testcaseID, ULONG testcaseStatus)
    {
        i32     ret     =   0;

        if ( NativeTestCaseStatusCallbackMeth != NULLVAL )
        {
			CALL_VOID_METHOD_NPARAMS(env, NativeTestCaseStatusCallbackMeth, NativeTestCaseStatusCallbackObj, 0, 2, (jint)testcaseID, (jint)testcaseStatus);
        }
    }


NATEXPORT void NATCALL NATNATIVEUNITTEST_natSetNativeTestCaseStatusCallback(NatEnv *env, jclass thisClass, jobject jTestCaseStatusHandler)
{
    int meth_index = 0;
    if (jTestCaseStatusHandler == 0)
    {
        if (NativeTestCaseStatusCallbackObj != 0)
        {
		   NAT_CLEAR_PERSIST_OBJECT(env, NativeTestCaseStatusCallbackObj);
        }
        NativeTestCaseStatusCallbackMeth = NULLVAL;
        NativeTestCaseStatusCallbackObj  = 0;
        ENGAPINativeUnitTest_TestCaseStatusRegisterHandler(NULL);
    }
    else
    {
		 NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jTestCaseStatusHandler);
		 if(clsp != NULL)
		 {
	        NativeTestCaseStatusCallbackObj = jTestCaseStatusHandler;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
		    NativeTestCaseStatusCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "nativeTestCaseStatusHandlerEvent", "(II)V");
		    NativeTestCaseStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, NativeTestCaseStatusCallbackObj);
	        ENGAPINativeUnitTest_TestCaseStatusRegisterHandler(NotifyJava_NativeTestCaseStatus);
		 }
    }
}

