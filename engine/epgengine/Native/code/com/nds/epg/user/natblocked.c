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
*  Task/Module Name    :  Native part of Block Channel Module                 *
*  File Name           :  natBlocked.c                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.6  $$Author:   ramarajb  $$Date:   12 Oct 2006 21:07:06  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "blocked.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natblocked.h"

/* Gets the maximum size of the blocked service list */
NATEXPORT jint NATCALL NATBLOCKED_natGetMaxListSize(NatEnv *env, jclass thisClass )
    {
        jint    ret     = JNI_ERROR;
        STATUS  status  = ERROR;
        LONG    size    = 0;

        status = ENGAPIBlockedGetMaxBlockedListSize(&size);

        if(status == OK)
        {
            ret = (jint) size;
        }

        return ret;
    }

/* Gets the number of services that have been blocked by the user */
NATEXPORT jint NATCALL NATBLOCKED_natGetBlockedListSize(NatEnv *env, jclass thisClass)
    {
        jint    ret     = JNI_ERROR;
        STATUS  status  = ERROR;
        LONG    size    = 0;

        status = ENGAPIBlockedGetBlockedListSize(&size);

        if(status == OK)
        {
            ret = (jint) size;
        }

        return ret;
    }

/* Checks if a given service channel number is already blocked or not */
NATEXPORT jboolean NATCALL NATBLOCKED_natIsBlocked(NatEnv *env, jclass thisClass, jint jServiceChannelNum)
    {
        BOOLEAN         isBlocked   =   FALSE;

        if (jServiceChannelNum > 0)
        {
            /* Check if the channel number is stored as a favourite */
            isBlocked   = ENGAPIBlockedIsBlocked((USHORT)jServiceChannelNum);
        }
        return (jboolean)isBlocked;

    }

/* Gets the maximum size of the blocked service category list */
NATEXPORT jint NATCALL NATBLOCKED_natGetMaxBlockedServiceCategoryListSize(NatEnv *env, jclass thisClass )
    {
        jint    ret     = JNI_ERROR;
        STATUS  status  = ERROR;
        LONG    size    = 0;

        status = ENGAPIBlockedGetMaxServiceCategoryListSize(&size);

        if(status == OK)
        {
            ret = (jint) size;
        }

        return ret;
    }

/* Gets the number of services that have been blocked by the user */
NATEXPORT jint NATCALL NATBLOCKED_natGetBlockedServiceCategoryListSize(NatEnv *env, jclass thisClass)
    {
        jint    ret     = JNI_ERROR;
        STATUS  status  = ERROR;
        LONG    size    = 0;

        status = ENGAPIBlockedGetBlockedServiceCategoryListSize(&size);

        if(status == OK)
        {
            ret = (jint) size;
        }

        return ret;
    }


