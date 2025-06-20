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
*  Task/Module Name    :  Native part of Prediction Module               *
*  File Name           :  natprediction.c                                  *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal Prediction module            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification                      *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   vijayp  $$Date:   Oct 13 2015        $ *
*                                                                                                                      *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#ifdef FEATURE_CONTENT_PREDICTION

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apimodem.h"
#include "appmgr.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "storage.h"
#include "favourites.h"
#include "autofav.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "jni.h"
#include "natprediction.h"

NATEXPORT jint NATCALL NATPREDICTION_natGetMaxPredictions(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jint predictionType)
{
    STATUS status = ERROR;
    jint jNumPredictions = 0;

    jNumPredictions = ENGAPIPredictionGetMaxPredictions((UBYTE)predictionType);

    return jNumPredictions;
}

NATEXPORT jint NATCALL NATPREDICTION_natStartPredictions(_in_ NatEnv *env, _in_ jclass thisClass, _in_ jobject jObjSvcLocator)
{
    STATUS status = ERROR;
    LOCATOR locArray[1] = {0};
    jint jRet = JNI_ERROR;

    if ((env != NULL) && (jObjSvcLocator != 0))
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjSvcLocator, &locArray[0]);

        if (status == OK)
        {
            status = ENGAPIPredictionTune(locArray, 1);
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

void com_nds_core_epg_prediction_shutdown(void)
{
    ENGAPIPredictionShutdown();
}
#endif /* FEATURE_CONTENT_PREDICTION */

