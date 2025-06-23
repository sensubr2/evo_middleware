/* ****************************************************************************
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
*  Task/Module Name    :  
*  File Name           :  imagelogger.c
*  Author              :  
*  Originated          : 
*
******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
extern void uChaiSetFinalizeCallback(void *glob, jobject instance, NATIVEFINALIZERFUNC func);

#include "mchai.h"
#include "load.h"       /* For the FDerr constants */
#include "platform.h"
#endif

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "natutil.h"

#include "apigui.h"
#include "api_dvci.h"
#include "api_cmm.h"

#if API == 40
#include "xtvtypes.h"
#endif

#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#ifndef FEATURE_STANDARD_JNI
#include "mch_intf.h"
#endif

#include "nat.h"
#include "natdavinci.h"
#if API == 40
#include "apihdtv.h"
#endif

/* For Logger */
#include "applog.h"
#include "davinciapi.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DAVINCI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


#ifdef FEATURE_STANDARD_JNI
#define raiseException(env,classname,message,errorval) NAT_SIGNAL_EXCEPTION(env,classname,message,errorval)
#endif

NATEXPORT void NATCALL Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCaptureOSD(NatEnv *env , jclass thisClass, jstring fileName, jint x, jint y, jint width, jint height)
{
    STATUS status = ERR_DAVINCI_FAILED;
    
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCaptureOSD"));

    if ((CollapseJavaStringToANSI(env, fileName) < 0))
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCaptureOSD -> NAT_EXCEPTION_ILLEGALARGS exception"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ILLEGALARGS, "Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCaptureOSD -> NULL pointer exception",(MCError)0);
        return;
    }
    else
    {
        status = APIDavinci_CaptureOSD(tempStringBuffer, (USHORT)x, (USHORT)y, (USHORT)width, (USHORT)height);
        raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
        EPGE_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCaptureOSD -> status = %d", status));
    }
    
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCaptureOSD"));
}


NATEXPORT jboolean NATCALL Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCompare(NatEnv *env, jclass thisClass, jstring fileName, jint x, jint y, jint width, jint height, jint tolerance)
{
    STATUS status = ERR_DAVINCI_FAILED;    
    BOOLEAN compStatus = FALSE;
    
    if ((CollapseJavaStringToANSI(env, fileName) < 0))
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCompare -> NAT_EXCEPTION_ILLEGALARGS exception"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ILLEGALARGS, "Java_com_nds_core_test_logger_Dv3ImageLogger_natCompare -> NULL pointer exception",(MCError)0);
        return FALSE;
    }
    else
    {
        status = APIDavinci_CompareImage(tempStringBuffer, (USHORT)x, (USHORT)y, (USHORT)width, (USHORT)height, (USHORT)tolerance, &compStatus);
        if((compStatus == TRUE) && (status == ERR_DAVINCI_OK))
        {
            EPGE_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCompare -> APIDavinci_CompareImage sucess"));  
            return TRUE;
        }
    }
    
    raiseExceptionWithMsg(env, status , NULL); /* if anything goes wrong - raise exception */
    EPGE_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCompare -> status = %d", status));

    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_logger_Dv3ImageLogger_natCompare"));
    return FALSE;
}

