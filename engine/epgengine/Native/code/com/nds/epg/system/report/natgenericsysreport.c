/****************************************************************************
 *  Copyright (c) 2019 Synamedia. All rights reserved
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  Native interface for  generic system report module.
 *  File Name           :  natgenericsysreport.c
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/

 /* System common headers */
#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"

#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#endif

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif

#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natutil.h"
#include "systemstring.h"
#include "nat.h"
#include "natdata.h"

/* AppEngine specific headers */
#include "systemreport.h"
#include "appenglog.h"

#include "natgenericsysreport.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GENERICSYSREPORT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static STATUS DeserializeRequestData(_in_ NatEnv *env, _in_ jobject jRequestData,
    _out_ SYSTEM_REPORT_REQUEST *request);


NATEXPORT jint NATCALL NATGENERICSYSREPORT_natGetSysReport(_in_ NatEnv *env, 
           _in_ jclass thisClass, _in_ jobject jRequestData, _out_ jobject jSystemReportInfo)
{
    SYS_REPORT_STATUS report_status = SYS_REPORT_STATUS_NOT_OK;
    SYSTEM_REPORT_REQUEST request = {0};
    ULONG request_id = SYS_REPORT_INVALID_REQUEST_ID;
    UBYTE *url = NULL;
    
    if (jRequestData != 0 && jSystemReportInfo != 0)
    {
        if (OK == DeserializeRequestData(env, jRequestData, &request))
        {
            report_status = ENGAPISysReportCreateURLRequest(&request, &request_id, &url);
            if (SYS_REPORT_STATUS_OK == report_status)
            {
                NATGENERICSYSREPORT_SerializeReport(env, request_id, url, jSystemReportInfo);
            }
        }

        /*Free dynamic memory allocated */
        if (NULL != url)
        {
            APIFree(url);
        }
        if (NULL != request.app_data)
        {
            APIFree(request.app_data);
        }
    }

  return report_status;
}

STATUS NATGENERICSYSREPORT_SerializeReport(_in_ NatEnv *env, _in_ ULONG request_id,
    _in_ UBYTE *url, _out_ jobject jSystemReportInfo)
{
    STATUS ret_status = NOT_OK;
    JNI_SYSTEM_REPORT_INFO_REF jni_system_report_info = NULLVAL;
    SYSTEM_REPORT_STATUS report_status = SYSTEM_REPORT_STATUS_OK;
    jstring jSystemReport = 0;

    jni_system_report_info = (JNI_SYSTEM_REPORT_INFO_REF)NAT_GET_OBJREF(env, jSystemReportInfo);

    if (NULLVAL != jni_system_report_info)
    {
        if (NULL != url)
        {
            jSystemReport = JavaStringFromCByteArray(env, url);
            SET_PERSISTENT_FLAG(env, jSystemReport);
            NAT_SET_OBJECT(env, jni_system_report_info, systemReport, NAT_SIG_JSTRING, jSystemReport);
            CLEAR_PERSISTENT_FLAG(env, jSystemReport);
        }

        NAT_SET_INT(env, jni_system_report_info, requestId, request_id);

        if (SYS_REPORT_INVALID_REQUEST_ID != request_id)
        {
            /*request_id invalid means will be generated asynch */
            report_status = SYSTEM_REPORT_STATUS_ASYNC;
        }
        NAT_SET_INT(env, jni_system_report_info, status, report_status);

        ret_status = OK;
    }

    EPGE_DBG(("NATGENERICSYSREPORT_SerializeSystemReport: ret_status = %d",ret_status));
    return ret_status;
}

/* Here goes static funtction definations */
static STATUS DeserializeRequestData(_in_ NatEnv *env, _in_ jobject jRequestData,
    _out_ SYSTEM_REPORT_REQUEST *request)
{
    STATUS status = NOT_OK;
    JNI_REQUEST_DATA_REF jni_request_data = NULLVAL;
    jstring jTempString = 0;
    u16 javaStringLen = 0;

    jni_request_data = (JNI_REQUEST_DATA_REF)NAT_GET_OBJREF(env, jRequestData);

    if (jni_request_data != NULLVAL)
    {
        request->request_flag = NAT_GET_INT(env, jni_request_data, flag);
        jTempString = NAT_GET_OBJECT(env, jni_request_data, appaData, NAT_SIG_JSTRING);
        if (jTempString != 0)
        {
            javaStringLen = (u16)NAT_GET_STRING_LEN(env, jTempString);
            request->app_data = (UBYTE *)APIMalloc(javaStringLen + 1);
            JavaStringToCDataArray(env, jTempString, request->app_data, javaStringLen);
        }
        else
        {
            EPGE_DBG(("DeserializeRequestData: appadata not set"));
        }

        status = OK;
    }

    return status;
}


