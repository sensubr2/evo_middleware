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
*  Task/Module Name    :  Native part of XTV Control Module                   *
*  File Name           :  natXTVControl.c                                     *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Settings related to Xtv  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.8  $$Author:   ramarajb  $$Date:   12 Oct 2006 21:03:18  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "apidev.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "dvbsim.h"
#include "stream.h"
#include "pluggabledevice.h"
/* VM Engine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natxtvcontrol.h"

/*serialises disk information*/
static XSTATUS SerialiseDiskSpace(void *env, JNI_DISKSPACE_INFO_REF jni_disk_space, DISKSPACE_INFO disk_space);

/* Gets the Disk Size */
NATEXPORT jint NATCALL NATXTVControl_natGetDiskSize(_in_ NatEnv* env, jclass thisClass, _in_ jint jDiskPartionType,_in_ jint jMode)
    {
        jint        jRet            = JNI_ERROR;
        XSTATUS     xstatus         = XSTATUS_OK;
        XULONG      disk_size       = 0;

        xstatus = ENGAPIXtvControlGetDiskSize((XTV_DISK_PARTITION_TYPE)jDiskPartionType,
                                                (XTV_DISK_USAGE_TYPE)jMode, &disk_size);
        if(xstatus == XSTATUS_OK)
        {
            jRet = disk_size;
        }
        else if(xstatus == XSTATUS_PARAM_ERROR)
        {
            jRet = JNI_PARAM_ERROR;
        }

        return jRet;
    }

/* Gets the disk duration time */
NATEXPORT jint NATCALL NATXTVControl_natGetDiskDurationTime(_in_ NatEnv* env, jclass thisClass, _in_ jint jDiskPartionType,
        _in_ jint jMode)
    {
        jint        jRet            = JNI_ERROR;
        XSTATUS     xstatus         = XSTATUS_OK;
        XLONG       disk_duration   = 0;

        xstatus = ENGAPIXtvControlGetDiskDurationTime((XTV_DISK_PARTITION_TYPE)jDiskPartionType,
                                                        (XTV_DISK_USAGE_TYPE)jMode, &disk_duration);
        if(xstatus == XSTATUS_OK)
        {
            jRet = disk_duration;
        }
        else if(xstatus == XSTATUS_PARAM_ERROR)
        {
            jRet = JNI_PARAM_ERROR;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVControl_natXTVControlGetDownloadedDiskSize( NatEnv* env, jclass thisClass)
    {
        jint        jRet                        = JNI_ERROR;
        XSTATUS     xstatus                     = XSTATUS_OK;
        XULONG      total_downloaded_disk_size  = 0;

        xstatus = ENGAPIXtvControlGetDownloadedDiskSize(&total_downloaded_disk_size);
        if(xstatus == XSTATUS_OK)
        {
            jRet = total_downloaded_disk_size;
        }
        else if(xstatus == XSTATUS_PARAM_ERROR)
        {
            jRet = JNI_PARAM_ERROR;
        }

        return jRet;
    }


/*If we pass ILLEGAL_DEVICE_HANDLE, this API will return the combined disk space of all connected devices*/
NATEXPORT jint NATCALL NATXTVControl_natXTVControlGetDiskSpaceInfo( NatEnv* env, jclass thisClass, jobject jObjDiskSpace)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    DISKSPACE_INFO      disk_space      = {0};
    JNI_DISKSPACE_INFO_REF jni_disk_space     = NULLVAL;

    jni_disk_space = (JNI_DISKSPACE_INFO_REF)NAT_GET_OBJREF(env, jObjDiskSpace);
    if(jni_disk_space)
    {
        xstatus = ENGAPIXtvControlGetDiskSpaceInfo((XTV_DISK_PARTITION_TYPE)(NAT_GET_INT(env, jni_disk_space, partionType)),
            ILLEGAL_DISK_HANDLE, &disk_space);
    if(xstatus == XSTATUS_OK)
    {
            xstatus = SerialiseDiskSpace(env, jni_disk_space, disk_space);

    }
    }
    return ((xstatus == XSTATUS_OK)? JNI_OK: JNI_ERROR);
}

NATEXPORT jint NATCALL NATXTVControl_natGetActualFreeDiskSize( NatEnv* env, jclass thisClass, jint jDiskPartionType)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XULONG          disk_size   = 0;

    xstatus = ENGAPIXtvControlGetActualFreeDiskSize((XTV_DISK_PARTITION_TYPE)jDiskPartionType, &disk_size);

    return ((xstatus == XSTATUS_OK)? ((jint)disk_size): JNI_ERROR);
}

/* Formats the Disk */
NATEXPORT jint NATCALL NATXTVControl_natFormatDisk(_in_ NatEnv* env, jclass thisClass, _in_ jint jDiskPartionType)
    {
        jint        jRet        = JNI_ERROR;
        XSTATUS     xstatus     = XSTATUS_OK;

        xstatus = ENGAPIXtvControlFormatDisk((XTV_DISK_PARTITION_TYPE)jDiskPartionType);
        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATXTVControl_natSetRBUpdateMode(NatEnv *env, jclass thisClass, jboolean jRBUpdateMode)
    {
        jint    jRet    =   JNI_ERROR;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT

        XSTATUS xstatus =   XSTATUS_ERROR;

         xstatus = ENGAPIXTVReviewBufferSetRBUpdateMode((BOOLEAN)jRBUpdateMode);

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        return jRet;
    }

/*static functions*/
static XSTATUS SerialiseDiskSpace(void *env, JNI_DISKSPACE_INFO_REF jni_disk_space, DISKSPACE_INFO disk_space)
    {
        /*jni_disk_space->jFullDiskSize = disk_space.full_disk_size;
        jni_disk_space->jUsedDiskSize = disk_space.used_disk_size;
        jni_disk_space->jFreeDiskSize = disk_space.free_disk_size;
        jni_disk_space->jEstimatedDiskSize = disk_space.estiamted_disk_size;
        jni_disk_space->jFullDiskDuration = disk_space.full_disk_duration;
        jni_disk_space->jUSedDiskDuration = disk_space.used_disk_duration;
        jni_disk_space->jFreeDiskDuration = disk_space.free_disk_duration;
        jni_disk_space->jEstimatedDuration= disk_space.estiamted_disk_duration;*/

        NAT_SET_INT(env, jni_disk_space, fullSize, disk_space.full_disk_size);
        NAT_SET_INT(env, jni_disk_space, usedSize, disk_space.used_disk_size);
        NAT_SET_INT(env, jni_disk_space, freeSize, disk_space.free_disk_size);
        NAT_SET_INT(env, jni_disk_space, estimatedSize, disk_space.estiamted_disk_size);
        NAT_SET_INT(env, jni_disk_space, fullDuration, disk_space.full_disk_duration);
        NAT_SET_INT(env, jni_disk_space, usedDuration, disk_space.used_disk_duration);
        NAT_SET_INT(env, jni_disk_space, freeDuration, disk_space.free_disk_duration);
        NAT_SET_INT(env, jni_disk_space, estimatedDuration, disk_space.estiamted_disk_duration);

		return XSTATUS_OK;
}

