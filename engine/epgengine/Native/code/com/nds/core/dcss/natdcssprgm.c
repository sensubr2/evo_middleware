/************************************************************************************
 *  Copyright (c)  : Synamedia
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  epgengine
 *  Task/Module Name    :  JNI DCSS intefaces for EPG
 *  File Name           :  natdcssprgm.c
 *  Author              :  Raghu S
 *  Originated          :
 *
 *************************************************************************************/
/* Std includes */
#include "type.h"
#include "string.h"
/* Middleware specific headers */
#include "xtvtypes.h"
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apievent.h"
#include "apidev.h"
/* AppEngine specific headers*/
#include "dcssprgm.h"
/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "jni.h"
#include "natutil.h"
#include "nds_comm.h"
#include "nat.h"
#include "natdcssprgm.h"
/* For Logger */
#include "applog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_NAT_DCSS_REPRG_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static jobject f_DCSSStatusCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_DCSSStatusCallBkMethod = NULLVAL;  /* The method pointer of the Java listener */

static jobject f_DCSSScanStatusCallBkObj = 0; /* The Java listener object ID */
static NAT_METHOD f_DCSSScanStatusCallBkMethod = NULLVAL;  /* The method pointer of the Java listener */

static NatEnv* gEnv = NULL;

/*Internal static functions */
static void NotifyJava_DCSSStatus(_in_ ULONG event_status);
/* This is notify function for DCSS TS Scan evens */
static void NotifyJava_DCSSScanStatus(_in_ ULONG event_status);

/*******************************************************************************
 *
 *  Function Name : NATDCSS_natDCSSStartReprogramming
 *  Description   : This function used to start reprogramming.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : JNI_OK/JNI_ERROR
 *
 ******************************************************************************/
 NATEXPORT jint NATCALL NATDCSS_natDCSSStartReprogramming(_in_ NatEnv* env,_in_ jclass thisClass)
 {
    jint ret = JNI_ERROR;

    EPGE_DBG(("NATDCSS_natDCSSStartReprogramming: ENTER in to function\n"));
    ret = ENGAPIDCSSStartReProgramming();
    if (OK == ret)
    {
        ret = JNI_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("NATDCSS_natDCSSStartReprogramming: FAILED.ret %d ",ret));
    }
    EPGE_DBG(("NATDCSS_natDCSSStartReprogramming: EXIT and returns status [%d] ", ret));

    return ret;
 }
 /*******************************************************************************
 *
 *  Function Name : NATDCSS_natDCSSStopReprogramming
 *  Description   : This function used to stop reprogramming.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : JNI_OK/JNI_ERROR
 *
 ******************************************************************************/
 NATEXPORT jint NATCALL NATDCSS_natDCSSStopReprogramming(_in_ NatEnv* env,_in_ jclass thisClass)
 {
    jint ret = JNI_ERROR;

    EPGE_DBG(("NATDCSS_natDCSSStopReprogramming: ENTER in to function\n"));

    if (OK == ENGAPIDCSSStopReProgramming())
    {
        ret = JNI_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("NATDCSS_natDCSSStopReprogramming: FAILED."));
    }
    EPGE_DBG(("NATDCSS_natDCSSStopReprogramming: EXIT and returns status [%d] ", ret));

    return ret;
 }
 /*******************************************************************************
 *
 *  Function Name : NATDCSS_natDCSSStartTSScan
 *  Description   : This function used to start DCSS TS Scan.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : JNI_OK/JNI_ERROR
 *
 ******************************************************************************/
 NATEXPORT jint NATCALL NATDCSS_natDCSSStartTSScan(_in_ NatEnv* env, _in_ jclass thisClass)
 {
    jint ret = JNI_ERROR;

    EPGE_DBG(("NATDCSS_natDCSSStartTSScan: ENTER in to function\n"));
    ret = ENGAPIDCSSStartTSScan();
    if (OK == ret)
    {
        ret = JNI_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("NATDCSS_natDCSSStartTSScan: FAILED."));
    }
    EPGE_DBG(("NATDCSS_natDCSSStartTSScan: EXIT and returns status [%d] ", ret));

    return ret;
 }
 /*******************************************************************************
 *  Function Name : NATDCSS_natDCSSStopTSScan
 *  Description   : This function used to stop DCSS TS scan.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : JNI_OK/JNI_ERROR
 *
 ******************************************************************************/
 NATEXPORT jint NATCALL NATDCSS_natDCSSStopTSScan(_in_ NatEnv* env,_in_ jclass thisClass)
 {
    jint ret = JNI_ERROR;

    EPGE_DBG(("NATDCSS_natDCSSStopTSScan: ENTER in to function\n"));

    if (OK == ENGAPIDCSSStopTSScan())
    {
        ret = JNI_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("NATDCSS_natDCSSStopTSScan: FAILED."));
    }
    EPGE_DBG(("NATDCSS_natDCSSStopTSScan: EXIT and returns status [%d] ", ret));

    return ret;
 }

/*******************************************************************************
 *
 *  Function Name : NATDCSS_natDCSSGetReprogrammingStatus
 *  Description   : This function used to get the current reprogramming status
 *  Parameters    : None
 *  Changes       :
 *  Returns       :JNI_OK/JNI_ERROR
 ******************************************************************************/
 NATEXPORT jint NATCALL NATDCSS_natDCSSGetReprogrammingStatus(_in_ NatEnv* env,_in_ jclass thisClass)
 {
    jint ret = JNI_ERROR;
    DCSS_REPROGRAMMING_STATUS reprogramming_status = DCSS_STATUS_NONE;

    EPGE_DBG(("NATDCSS_natDCSSGetReprogrammingStatus: ENTER in to function\n"));
    if (OK == ENGAPIDCSSGetReprogrammingStatus(&reprogramming_status))
    {
        ret = JNI_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("NATDCSS_natDCSSGetReprogrammingStatus: FAILED."));
    }
    EPGE_DBG(("NATDCSS_natDCSSGetReprogrammingStatus: EXIT from function\n"));

    return (jint)reprogramming_status;
 }

/*******************************************************************************
 *
 *  Function Name : NATDCSS_natDCSSSetReprogrammingStatusCallback
 *  Description   : This function used to send the dcss ecents to epg
 *  Parameters    : [in] jDCSSStatusListener
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

NATEXPORT void NATCALL NATDCSS_natDCSSSetReprogrammingStatusCallback(_in_ NatEnv *env ,_in_ jclass thisClass, jobject jDCSSStatusListener)
{

    NAT_CLASSREF clsp = NULLVAL;
    int firstMethodIndx = 0;

    EPGE_DBG(("NATDCSS_natDCSSSetReprogrammingStatusCallback: ENTER in to function\n"));
    if ((env == NULL) || (jDCSSStatusListener == 0))
    {
        ENGAPIDCSSRegisterReProgrammingNotificationHandler(NULL);

        if (f_DCSSStatusCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_DCSSStatusCallBkObj);
            f_DCSSStatusCallBkObj  = 0;
        }
           f_DCSSStatusCallBkMethod = NULL;
           EPGE_ERROR_DBG(("NATDCSS_natDCSSSetReprogrammingStatusCallback: env is NULL"));
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env,jDCSSStatusListener);
        if (clsp != NULL)
        {
           f_DCSSStatusCallBkObj = jDCSSStatusListener;
#ifndef FEATURE_STANDARD_JNI
           firstMethodIndx = clsp->first_method_index;
#endif
           f_DCSSStatusCallBkMethod = NAT_GET_METHOD(env, clsp, firstMethodIndx, "DCSSStatusEvent", "()V");
           if(f_DCSSStatusCallBkObj != (jobject)0)
           {
              NAT_SET_PERSIST_OBJECT((Globals *)env, f_DCSSStatusCallBkObj);
           }
           gEnv = env;
           ENGAPIDCSSRegisterReProgrammingNotificationHandler(NotifyJava_DCSSStatus);
        }
        else
        {
           EPGE_DBG(("NATDCSS_natDCSSSetReprogrammingStatusCallback: Failed to set call back"));
        }

    }
    EPGE_DBG(("NATDCSS_natDCSSSetReprogrammingStatusCallback: EXIT from function\n"));
}

/*******************************************************************************
 *
 *  Function Name : NotifyJava_DCSSStatus
 *  Description   : Callback function for DCSS status
 *  Parameters    : [in] event_status
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void NotifyJava_DCSSStatus(_in_ ULONG event_status)
{
    EPGE_DBG(("NotifyJava_DCSSStatus: ENTER in to function\n"));

    if(f_DCSSStatusCallBkMethod != NULL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv,f_DCSSStatusCallBkMethod,
                       f_DCSSStatusCallBkObj,
                       0,   /* refs mask */
                       1,   /* num params */
                       (jint)event_status);
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyJava_DCSSStatus: f_DCSSStatusCallBkMethod is NULL"));
    }
    EPGE_DBG(("NotifyJava_DCSSStatus: EXIT in to function\n"));
}

/*******************************************************************************
 *
 *  Function Name : com_nds_core_dcssreprog_shutdown
 *  Description   : Shutdown function for DCSS
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void  com_nds_core_dcssreprog_shutdown(void)
{
   ENGAPIDCSSRegisterReProgrammingNotificationHandler(NULL);
   if (0 != f_DCSSStatusCallBkObj)
   {
      NAT_CLEAR_PERSIST_OBJECT(gEnv, f_DCSSStatusCallBkObj);
      f_DCSSStatusCallBkObj = 0;
   }
   ENGAPINetworkSearchRegisterDCSSSearchHandler(NULL);
   if (0 != f_DCSSScanStatusCallBkObj)
   {
      NAT_CLEAR_PERSIST_OBJECT(gEnv, f_DCSSScanStatusCallBkObj);
      f_DCSSScanStatusCallBkObj = 0;
   }
   f_DCSSStatusCallBkMethod = NULL;
   f_DCSSScanStatusCallBkObj = NULL;
   gEnv = NULL;
}

/*******************************************************************************
 *
 *  Function Name : NATDCSS_natDCSSSetTSScanStatusCallback
 *  Description   : This function used to send the dcss ts scan events to epg
 *  Parameters    : [in] jDCSSScanStatusListener
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
NATEXPORT void NATCALL NATDCSS_natDCSSSetTSScanStatusCallback(_in_ NatEnv *env ,_in_ jclass thisClass, jobject jDCSSScanStatusListener)
{

    NAT_CLASSREF clsp = NULLVAL;
    int first_method_index = 0;

    EPGE_DBG(("NATDCSS_natDCSSSetTSScanStatusCallback: ENTER in to function\n"));
    if ((env == NULL) || (jDCSSScanStatusListener == 0))
    {
        ENGAPINetworkSearchRegisterDCSSSearchHandler(NULL);

        if (f_DCSSScanStatusCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_DCSSScanStatusCallBkObj);
            f_DCSSScanStatusCallBkObj  = 0;
        }
           f_DCSSScanStatusCallBkMethod = NULL;
           EPGE_ERROR_DBG(("NATDCSS_natDCSSSetTSScanStatusCallback: env is NULL"));
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env,jDCSSScanStatusListener);
        if (clsp != NULL)
        {
           f_DCSSScanStatusCallBkObj = jDCSSScanStatusListener;
#ifndef FEATURE_STANDARD_JNI
           first_method_index = clsp->first_method_index;
#endif
           f_DCSSScanStatusCallBkMethod = NAT_GET_METHOD(env, clsp, first_method_index, "DCSSStatusEvent", "()V");
           if(f_DCSSScanStatusCallBkObj != (jobject)0)
           {
              NAT_SET_PERSIST_OBJECT((Globals *)env, f_DCSSScanStatusCallBkObj);
           }
           gEnv = env;
           ENGAPINetworkSearchRegisterDCSSSearchHandler(NotifyJava_DCSSScanStatus);
        }
        else
        {
           EPGE_DBG(("NATDCSS_natDCSSSetTSScanStatusCallback: Failed to set call back"));
        }

    }
    EPGE_DBG(("NATDCSS_natDCSSSetReprogrammingStatusCallback: EXIT from function\n"));
}

/*******************************************************************************
 *
 *  Function Name : NotifyJava_DCSSScanStatus
 *  Description   : Callback function for DCSS Scan status
 *  Parameters    : [in] event_status
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void NotifyJava_DCSSScanStatus(_in_ ULONG event_status)
{
    EPGE_DBG(("NotifyJava_DCSSScanStatus: ENTER in to function\n"));

    if(f_DCSSScanStatusCallBkMethod != NULL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv,f_DCSSScanStatusCallBkMethod,
                       f_DCSSScanStatusCallBkObj,
                       0,   /* refs mask */
                       1,   /* num params */
                       (jint)event_status);
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyJava_DCSSScanStatus: f_DCSSScanStatusCallBkMethod is NULL"));
    }
    EPGE_DBG(("NotifyJava_DCSSScanStatus: EXIT in to function\n"));
}


