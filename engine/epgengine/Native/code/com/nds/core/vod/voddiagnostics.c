/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  
*  Task/Module Name    :  VM native methods
*  File Name           :  voddiagnositcs.c
*  Author              :  SHIV KEDIA
*  Originated          :  
*
*  Description         :  Native code to read the VOD Diagnostics data.
*                      :  VOD Diagnostics data can be taken through CORE api.
*
******************************************************************************/
#include <string.h>
#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "type.h"
#include "hditype.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "apitype.h"
#include "com_nds.h"
#include "nat.h"
#include "nds_comm.h"
#include "api_cmm.h"
#include "apigui.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apierror.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apioig.h"
#include "apisienq.h"
#include "apirtc.h"
#include "appmgr.h"

#include "apicagen.h"
#include "appip.h"
#include "natdata.h"

/* VMEngine specific headers */
#include "jni.h"
#include "vod.h"


static jint getSessionID(void* env, jint jSessionType,jbyteArray jSessionID);
static jint getVODDiagnosticsDataAsIntegerObject(void* env, jint jDiagnosticsType,jobject jIntObj);
static jint getVODDiagnosticsDataAsLongObject(void* env, jint jDiagnosticsType,jobject jLongObj);


typedef enum vod_diagnostics_type
{
    /***********************************************************
     The following values should be in 
     synch with package com.nds.core.vod.VODDiagnostics.java
    ************************************************************/
   
    /*1*/ 	SRM_SESSION_ID = 1,
    /*2*/ 	CONTROL_SESSION_ID,
    /*3*/ 	TUNING_FREQUENCY,
    /*4*/ 	SYMBOL_RATE,
    /*5*/ 	MODULATION_MODE,
    /*6*/ 	SERVICE_ID,
    /*7*/ 	TRANSPORT_STREAM_ID,
	/*8*/ 	LAST_SRM_SESSION_STATUS,
	/*9*/ 	LAST_CONTROL_SESSION_STATUS,
	/*10*/	SESSION_START_TIME,
	/*11*/	SESSION_END_TIME,
	/*12*/	SESSION_FAILURES_COUNT
} VOD_DIAGNOSTICS_TYPE;

/*****************************************************************************
*
* Function Name : Java_com_nds_core_vod_VODDiagnostics_getDiagnosticsData().
* Description   : 
*                 
* Parameters    : IN  : env - JAVA run time environment
*               : IN  : jDiagnosticType - the enum VOD_DIAGNOSTICS_TYPE to represent the 
*							diagnostics that is needed
*               : IN  : jObj - the out parameter 
* Changes       : 
* Returns       : status : JNI_ERROR/JNI_OK
*
*****************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_vod_VODDiagnostics_getDiagnosticsData(NatEnv* env, jclass thisCLass, jint jDiagnosticType, jobject jObj)
{
	jint ret_val = JNI_ERROR;
	switch(jDiagnosticType)
	{
	    case MODULATION_MODE:
	    case SERVICE_ID:
	    case TRANSPORT_STREAM_ID:
	    case LAST_SRM_SESSION_STATUS:
	    case LAST_CONTROL_SESSION_STATUS:
			ret_val= getVODDiagnosticsDataAsIntegerObject(env,jDiagnosticType,jObj);
			break;
	    case TUNING_FREQUENCY:
	    case SYMBOL_RATE:
	    case SESSION_START_TIME:
	    case SESSION_END_TIME:
	    case SESSION_FAILURES_COUNT:
			ret_val= getVODDiagnosticsDataAsLongObject(env,jDiagnosticType,jObj);
			break;
	    case SRM_SESSION_ID:
	    case CONTROL_SESSION_ID:
			ret_val = getSessionID(env,jDiagnosticType,(jbyteArray)jObj);
			break;
		 default:
	        /* default - do nothing*/
		 break;
	}
	return ret_val;
}

/*****************************************************************************
* Function Name : getSessionID().
* Description   : static method to get the session id from core
*                 
*
* Parameters    : IN  : 
*               : IN  : env - JAVA run time environment
*               : IN  : jSessionType - the enum VOD_DIAGNOSTICS_TYPE to represent the 
*							diagnostics that is needed
*               : IN  : jbyteArray - jSessionID the out parameter 
*               : IN  : 
* Changes       : 
* Returns       : jint : JNI_OK / JNI_ERROR
*
*****************************************************************************/
static jint getSessionID(void* env, jint jSessionType,jbyteArray jSessionID)
{
    jint    ret_val     = JNI_ERROR;
    STATUS  status      = ERROR;
    UBYTE   *jBuffer    = NULL;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data = {0};

    diag_data.nwDevType = INVALID_DEV;

    if ((env != NULL) && (jSessionID != 0))
    {
        jBuffer = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jSessionID);
        if(jBuffer != NULL)
        {
            switch(jSessionType)
            {
                case SRM_SESSION_ID:
                    diag_data.diagInfoType = VOD_LAST_SRM_SESSION_ID;
                break;
                case CONTROL_SESSION_ID:
                    diag_data.diagInfoType = VOD_LAST_CONTROL_SESSION_ID;
                break;
                default:
                /* default - do nothing*/
                break;
            }
        
        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS, (void*)&diag_data);

            if(OK == status)
            {
                if((jSessionType == SRM_SESSION_ID )&&(diag_data.info.vod_last_srm_session_id != NULL))
                {
                    memcpy(jBuffer,diag_data.info.vod_last_srm_session_id,SESSION_ID_LENGTH);
                    ret_val = JNI_OK;	
                }
                if((jSessionType == CONTROL_SESSION_ID )&&(diag_data.info.vod_last_control_session_id != NULL))
                {
                    memcpy(jBuffer,diag_data.info.vod_last_control_session_id,SESSION_ID_LENGTH);
                    ret_val = JNI_OK;	
                }
            }
                    NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jSessionID, jBuffer);
        }
    }
    return ret_val;    
}

/*****************************************************************************
* Function Name : getVODDiagnosticsDataAsIntegerObject().
* Description   : static method to get diagnostics data for VOD from core
*                 
*
* Parameters    : IN  : 
*               : IN  : env - JAVA run time environment
*               : IN  : jDiagnosticsType - the enum VOD_DIAGNOSTICS_TYPE to represent the 
*							diagnostics that is needed
*               : IN  : jobject - jobject the out parameter 
*               : IN  : 
* Changes       : 
* Returns       : jint : JNI_OK / JNI_ERROR
*
*****************************************************************************/
static jint getVODDiagnosticsDataAsIntegerObject(void* env, jint jDiagnosticsType,jobject jIntObj)
{
    jint    ret_val     = JNI_ERROR	;
    STATUS  status      = ERROR	;
    NAT_INT_OBJREF integer_obj = NULLVAL;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data = {0};

    diag_data.nwDevType = INVALID_DEV;
    
    if ((env != NULL) && (jIntObj != 0))
    {
        switch(jDiagnosticsType)
        {
        case MODULATION_MODE:
            diag_data.diagInfoType = VOD_LAST_MODULATION_TYPE;
            break;
        case SERVICE_ID:
            diag_data.diagInfoType = VOD_LAST_SERVICE_ID;
            break;
        case TRANSPORT_STREAM_ID:
            diag_data.diagInfoType = VOD_LAST_TS_ID;
            break;
        case LAST_SRM_SESSION_STATUS:
            diag_data.diagInfoType = VOD_LAST_SRM_SESSION_STATUS;
            break;
        case LAST_CONTROL_SESSION_STATUS:
            diag_data.diagInfoType = VOD_LAST_CONTROL_SESSION_STATUS;
            break;
        default:
            /* default - do nothing*/
            break;
        }

        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS, (void*)&diag_data);

        if(OK == status)
        {
            integer_obj = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jIntObj);

            switch(jDiagnosticsType)
            {
            case MODULATION_MODE:
                NAT_SET_INT(env, integer_obj, value, (jint)diag_data.info.vod_last_modulation_type);
                ret_val = JNI_OK;
                break;
            case SERVICE_ID:
                NAT_SET_INT(env, integer_obj, value, (jint)diag_data.info.vod_last_service_id);
                ret_val = JNI_OK;
                break;
            case TRANSPORT_STREAM_ID:
                NAT_SET_INT(env, integer_obj, value, (jint)diag_data.info.vod_last_ts_id);
                ret_val = JNI_OK;
                break;
            case LAST_SRM_SESSION_STATUS:
                NAT_SET_INT(env,objref,field,value)(env, integer_obj, value, (jint)diag_data.info.vod_last_srm_session_status);
                ret_val = JNI_OK;
                break;
            case LAST_CONTROL_SESSION_STATUS:
                NAT_SET_INT(env,objref,field,value)(env, integer_obj, value, (jint)diag_data.info.vod_last_control_session_status);
                ret_val = JNI_OK;
                break;
                default:
                break;
            }
        }
    }

     return ret_val;    
}

/*****************************************************************************
* Function Name : getVODDiagnosticsDataAsLongObject().
* Description   : static method to get diagnostics data for VOD from core
*                 
* Parameters    : IN  : env - JAVA run time environment
*               : IN  : jDiagnosticsType - the enum VOD_DIAGNOSTICS_TYPE to represent the 
*							diagnostics that is needed
*               : IN  : jobject - jobject long parameters the out parameter 
* Changes       : 
* Returns       : jint : JNI_OK / JNI_ERROR
*
*****************************************************************************/
static jint getVODDiagnosticsDataAsLongObject(void* env, jint jDiagnosticsType,jobject jLongObj)
{
    STATUS  status  = ERROR;
    jint    ret_val = JNI_ERROR	;
    NAT_LONG_OBJREF long_obj = NULLVAL;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data = {0};    
    ULONG ansi_time = 0;

    diag_data.nwDevType = INVALID_DEV;

    if ((env != NULL) && (jLongObj != 0))
    {
        switch(jDiagnosticsType)
        {
            case TUNING_FREQUENCY:
                diag_data.diagInfoType = VOD_LAST_FREQUENCY;
                break;
            case SYMBOL_RATE:
                diag_data.diagInfoType = VOD_LAST_SYMBOL_RATE;
                break;
            case SESSION_START_TIME:
                diag_data.diagInfoType = VOD_START_OF_LAST_SESSION_DATE_AND_TIME;
                break;
            case SESSION_END_TIME:
                diag_data.diagInfoType = VOD_END_OF_LAST_SESSION_DATE_AND_TIME;
                break;
            case SESSION_FAILURES_COUNT:
                diag_data.diagInfoType = VOD_SESSION_FAILURES_COUNT;
                break;
            default:
                /* default - do nothing*/
                break;
        }

        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS, (void*)&diag_data);

        if(OK == status)
        {
            long_obj = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jLongObj);

            switch(jDiagnosticsType)
            {
                case TUNING_FREQUENCY:
                    NAT_SET_LONG_FROM_CINT(env, long_obj, value, diag_data.info.vod_last_frequency);
                    ret_val = JNI_OK;
                    break;
                case SYMBOL_RATE:
                    NAT_SET_LONG_FROM_CINT(env, long_obj, value, diag_data.info.vod_last_symbol_rate);
                    ret_val = JNI_OK;
                    break;
                case SESSION_START_TIME:
                    APINdsTimeToAnsiTimeType(&(diag_data.info.vod_start_of_last_session_data_and_time),&ansi_time);
                    NAT_SET_LONG_FROM_CINT(env, long_obj, value, ansi_time);
                    ret_val = JNI_OK;
                    break;
                case SESSION_END_TIME:
                    APINdsTimeToAnsiTimeType(&(diag_data.info.vod_end_of_last_session_data_and_time),&ansi_time);
                    NAT_SET_LONG_FROM_CINT(env, long_obj, value, ansi_time);
                    ret_val = JNI_OK;
                    break;
                case SESSION_FAILURES_COUNT:
                    NAT_SET_LONG_FROM_CINT(env, long_obj, value, diag_data.info.vod_session_failures_count);
                    ret_val = JNI_OK;
                    break;
                default:
                    break;
            }
        }
    }

return ret_val;    
}

#endif /*#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD)) */
