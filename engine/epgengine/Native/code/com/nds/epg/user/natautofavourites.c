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
*  Task/Module Name    :  Native part of Auto Favourites Module               *
*  File Name           :  natautofavorites.c                                  *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal Auto Favourites module            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   vijayp  $$Date:   Jul 23 2009 10:33:36  $    *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#ifdef FEATURE_AUTO_FAVOURITES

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
#include "natautofavourites.h"

/* Enables / Disables Auto Favourites Logging. */
NATEXPORT jint NATCALL NATAUTOFAVOURITES_natEnableAutoFavourites(NatEnv *env, jclass thisClass, jboolean jIsEnable)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;

    status = ENGAPIAutoFavouritesEnableStatEngine((BOOLEAN)jIsEnable);

    if(status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Enables / Disables Auto Favourites Logging. */
NATEXPORT jboolean NATCALL NATAUTOFAVOURITES_natIsAutoFavouritesEnabled(NatEnv *env, jclass thisClass)
{
    STATUS status = ERROR;
    jboolean jIsEnable = JNI_FALSE;
    BOOLEAN is_enabled = FALSE;

    status = ENGAPIAutoFavouritesIsStatEngineEnabled(&is_enabled);

    if((status == OK) && (is_enabled == TRUE))
    {
        jIsEnable = JNI_TRUE;
    }

    return jIsEnable;
}

/* Gives the MAX size of service suppression list, supported for the project. */
NATEXPORT jint NATCALL NATAUTOFAVOURITES_natGetMaxSuppressedSvcListSize(NatEnv *env, jclass thisClass)
{
    return (jint)EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES;
}

#endif /* FEATURE_AUTO_FAVOURITES */

