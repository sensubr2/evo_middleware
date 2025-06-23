/*******************************************************************************
*           Copyright (c) 2007       : NDS - News Digital Systems               
*                                                                               
*            P R O P R I E T A R Y       C O N F I D E N T I A L                
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.         
* without whose prior written permission its contents must not be published,    
* adapted or reproduced in any form or disclosed or issued to any third party.  
********************************************************************************
*                                                                               
*  Project Name        :  epgengine                                             
*  Task/Module Name    :  Native part of OIG configuration Query                
*  File Name           :  natoig.c                                              
*  Author              :  Ashsih G                                              
*  Originated          :                                                        
*                                                                               
*  Description         :  Native part for OIG configuration of EPGE             
*                                                                               
*******************************************************************************/

/*  System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apioig.h"
#include "apimodem.h"
#include "apicagen.h"
#include "apisienq.h"
#include "apidld.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif 
#include "jni.h"
#include "natutil.h"
#include "nds_comm.h"
#include "natdata.h"
#include "natoig.h"

#include "clientdef.h"

/*          Functions                       */
NATEXPORT jstring NATCALL NATOIG_natGetClassificationKey(NatEnv * env, jclass thisClass)
{
    STATUS status = ERROR;
    char classification_key[CLASSIFICATION_KEY_MAX_LENGTH];
    jstring jClassificationKey = 0;

    if (env != NULL)
    {
        status = CLIENT_GetClassificationKey((char *)&classification_key);
        if (status == OK)
        {
            jClassificationKey = JavaStringFromCByteArray(env,(UBYTE *)&classification_key);
        }
    }
    return jClassificationKey;
}

NATEXPORT jstring NATCALL NATOIG_natGetPosterClassificationKey(NatEnv * env, jclass thisClass)
{
    STATUS status = ERROR;
    char poster_classification_key[POSTER_CLASSIFICATION_KEY_MAX_LENGTH];
    jstring jPosterClassificationKey = 0;

    if (env != NULL)
    {
        status = CLIENT_GetPosterClassificationKey((char *)&poster_classification_key);
        if (status == OK)
        {
            jPosterClassificationKey = JavaStringFromCByteArray(env,(UBYTE *)&poster_classification_key);
        }
    }
    return jPosterClassificationKey;
}

NATEXPORT jint NATCALL NATOIG_natGetCatalogIDPosition(NatEnv * env, jclass thisClass)
{
    STATUS status = ERROR;
    UBYTE catalogue_id_position = 0;
    jint jRet = JNI_ERROR;

    if (env != NULL)
    {
        status = CLIENT_GetCatalogIDPosition(&catalogue_id_position);
        if (status == OK)
        {
            jRet = (jint)catalogue_id_position;
        }
    }
    return jRet;
}

/*END OF FILE*/

