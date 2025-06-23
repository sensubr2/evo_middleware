/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  DynamicLite                                         *
*  Task/Module Name    :  Native part of AdManager Module                     *
*  File Name           :  natepgads.c                                         *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  JNI module to deal with AdManager                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <time.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"

#include "xtv1_037.h"

#include "memcfg.h"
#include "appbase.h"
#include "epgads.h"
/* VMEngine specific headers */
#include "nat.h"
#include "vm_defs.h"
#include "nds_comm.h"
#include "com_nds.h"
#include "natdvbstringutil.h"
#include "natepgads.h"
#include "natutil.h"
#include "jni.h"

void
    com_nds_core_epg_epgads_shutdown(void);

/* For Acquisition status */
static jobject f_adAcquisitionStatusCallbackObj = 0;
static FDMethod *f_AdAcquisitionStatusCallbackMeth = NULL;

/* For Autonomous Ad Trigger */
static jobject f_autoAdCallbackObj = 0;
static FDMethod *f_autoAdCallbackMeth = NULL;

static void NotifyJava_AdAcquisitionStatusChange(_in_ int status);

static void NotifyJava_AutoAd(_in_ USHORT zone_id);

static jint SerialiseAdAsset(NatEnv* env,jobject jObjAdAsset,EPG_AD_ASSET_INFO* epg_ad_asset);

static jint DeSerialiseAdAsset(NatEnv* env,jobject jObjAdAsset, EPG_AD_ASSET_INFO* ad_asset);

static jint
    SerialiseAdAssetList(NatEnv *env, jobjectArray jObjArrayAdAssetList, jint jStartIdx,
        jint jNumAds,  EPG_AD_ASSET_LIST *ad_asset_list);

NATEXPORT void NATCALL NATEPGADS_natSetAdAcquisitionStatusCallback(NatEnv *env,
                                         jclass thisClass,jobject jAdAcquisitionHandlerObj)
{
    Class *clsp = NULL;

    if ((env == NULL) || (jAdAcquisitionHandlerObj == 0))
    {
        ENGAPIEPGADSRegisterAdAcquistionHandler(NULL);

        if (f_adAcquisitionStatusCallbackObj)
        {
            clear_persistent_flag((Globals *)env, f_adAcquisitionStatusCallbackObj);
            f_adAcquisitionStatusCallbackObj  = 0;
        }
        f_AdAcquisitionStatusCallbackMeth = NULL;
    }
    else
    {
        clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jAdAcquisitionHandlerObj));
        f_adAcquisitionStatusCallbackObj = jAdAcquisitionHandlerObj;
        f_AdAcquisitionStatusCallbackMeth = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
        set_persistent_flag((Globals *)env, f_adAcquisitionStatusCallbackObj);
        ENGAPIEPGADSRegisterAdAcquistionHandler(NotifyJava_AdAcquisitionStatusChange);
    }
}

NATEXPORT void NATCALL NATEPGADS_natSetAutoAdCallback(NatEnv *env,
                                         jclass thisClass, jobject jAutoAdHandlerObj)
{
    Class *clsp = NULL;

    if ((env == NULL) || (jAutoAdHandlerObj == 0))
    {
        ENGAPIEPGADSRegisterAutoAdHandler(NULL);

        if (f_autoAdCallbackObj)
        {
            clear_persistent_flag((Globals *)env, f_autoAdCallbackObj);
            f_autoAdCallbackObj  = 0;
        }
        f_autoAdCallbackMeth = NULL;
    }
    else
    {
        clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jAutoAdHandlerObj));
        f_autoAdCallbackObj = jAutoAdHandlerObj;
        f_autoAdCallbackMeth = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
        set_persistent_flag((Globals *)env, f_autoAdCallbackObj);
        ENGAPIEPGADSRegisterAutoAdHandler(NotifyJava_AutoAd);
    }
}


NATEXPORT jint NATCALL NATEPGADS_natStartAdAcquisition(NatEnv *env, jclass thisClass)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;

    status = ENGAPIEPGADSStartAdAcquisition();

    if(status == OK)
    {
        ret = JNI_OK;
    }
    return ret;
}

NATEXPORT jint NATCALL NATEPGADS_natGetAdAsset(NatEnv *env, jclass thisClass,jint jZoneID,jobject jObjAdAsset)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    EPG_AD_ASSET_INFO epg_ad_asset = {0};

    status = ENGAPIEPGADSGetAdAsset((ULONG)jZoneID,&epg_ad_asset);

    if(status == OK)
    {
        ret = SerialiseAdAsset(env, jObjAdAsset, &epg_ad_asset);
    }
    return ret;
}

NATEXPORT jint NATCALL NATEPGADS_natGetNumofAdAssets(NatEnv *env, jclass thisClass,jint jZoneID)
{
    return ENGAPIEPGADSGetNumOfAdAssets((ULONG)jZoneID);
}

NATEXPORT void NATCALL NATEPGADS_natSetDisplayStatus(NatEnv *env, jclass thisClass, jobject jObjAdAsset, jint jDisplayStatus)
{
    EPG_AD_ASSET_INFO epg_ad_asset = {0};
    jint ret = JNI_ERROR;

    ret = DeSerialiseAdAsset(env,jObjAdAsset,&epg_ad_asset);
    if(ret == JNI_OK)
    {
        ENGAPIEPGADSSetAdDisplayStatus(&epg_ad_asset, (ULONG)jDisplayStatus);
    }
}

NATEXPORT jint NATCALL NATEPGADS_natGetAdAssetList(NatEnv *env, jclass thisClass,jint jZoneID,
        jobjectArray jObjArrayAdAssetList, jint jStartIdx, jint jNumAds)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    EPG_AD_ASSET_LIST epg_ad_asset_list = {0};

    epg_ad_asset_list.ad_asset_list_size = jNumAds;
    epg_ad_asset_list.ad_asset_info = (EPG_AD_ASSET_INFO*) APIMalloc((jNumAds)*sizeof(EPG_AD_ASSET_INFO));

    if(epg_ad_asset_list.ad_asset_info != NULL)
    {
	 memset(epg_ad_asset_list.ad_asset_info,0,(jNumAds)*sizeof(EPG_AD_ASSET_INFO));
        status = ENGAPIEPGADSGetAdAssetList((ULONG)jZoneID,&epg_ad_asset_list);
        if(status == OK)
        {
            ret = SerialiseAdAssetList(env,jObjArrayAdAssetList,jStartIdx,jNumAds,&epg_ad_asset_list);
        }
        APIFree(epg_ad_asset_list.ad_asset_info);
    }

    return ret;
}

NATEXPORT jint NATCALL NATEPGADS_natStartAdPersistence(NatEnv *env, jclass thisClass)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;

    status = ENGAPIEPGADSStartAdPersistence();

    if(status == OK)
    {
        ret = JNI_OK;
    }
    return ret;
}

NATEXPORT void NATCALL NATEPGADS_natInitializeAdManager(NatEnv *env, jclass thisClass)
{
    ENGAPIEPGADSInitializeAdManager();
}

NATEXPORT jint NATCALL NATEPGADS_natGetAdAssetByAssetID(NatEnv *env, jclass thisClass,jint jAssetID,jobject jObjAdAsset)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    EPG_AD_ASSET_INFO epg_ad_asset = {0};

    status = ENGAPIEPGADSGetAdAssetByAssetID((ULONG)jAssetID,&epg_ad_asset);

    if(status == OK)
    {
        ret = SerialiseAdAsset(env, jObjAdAsset, &epg_ad_asset);
    }
    return ret;
}

static void
    NotifyJava_AdAcquisitionStatusChange(_in_ int status)
    {
        i32 ret =   0;

        if(f_AdAcquisitionStatusCallbackMeth != NULL)
        {
            ret = CallVoidMethod(f_AdAcquisitionStatusCallbackMeth,
                           f_adAcquisitionStatusCallbackObj,
                           0,   /* refs mask */
                           1,   /* num params */
                           (jbyte)status);

            CheckCallVoidMethodReturn(ret);
        }
    }

static void
    NotifyJava_AutoAd(_in_ USHORT zone_id)
    {
        i32 ret = 0;

        if(f_autoAdCallbackMeth != NULL)
        {
            ret = CallVoidMethod(   f_autoAdCallbackMeth,
                                    f_autoAdCallbackObj,
                                    0,   /* refs mask */
                                    1,   /* num params */
                                    (jint)zone_id);

            CheckCallVoidMethodReturn(ret);
        }
    }

static jint SerialiseAdAsset(NatEnv* env,jobject jObjAdAsset, EPG_AD_ASSET_INFO* ad_asset)
{
    jint ret = JNI_ERROR;
    JNI_AD_ASSET*   jni_ad_asset = NULL;
    DVB_STRING text_asset = {{0}};
    jbyteArray jTempLink = 0;
    jstring    jTempURL = 0;

    if(jObjAdAsset !=0 && ad_asset != NULL)
    {
        jni_ad_asset = (JNI_AD_ASSET *)GET_OBJPTR(env, jObjAdAsset);

        if(jni_ad_asset != NULL)
        {
            jni_ad_asset->jAssetType= ad_asset->asset_type;
            jni_ad_asset->jZoneID   = ad_asset->zone_id;
            jni_ad_asset->jCampaignID = ad_asset->campaign_id;
            jni_ad_asset->jAssetID = ad_asset->asset_id;
            jni_ad_asset->jDuration = ad_asset->duration;

            /*
             * Empty string is passed with valid address to JavaByteArrayFromCByteArray
             * Allocates memory for '\0' char and returns valid address
             */
            if(ad_asset->link[0] != 0)
            {
                jTempLink = JavaByteArrayFromCByteArray(env, ad_asset->link);
                jni_ad_asset = (JNI_AD_ASSET *)GET_OBJPTR(env, jObjAdAsset);
                if(jni_ad_asset != NULL)
                {
                   jni_ad_asset->jLink = jTempLink;
                }
            }

            switch(jni_ad_asset->jAssetType)
            {
                case EPGADS_ASSET_TYPE_TEXT:
                     memcpy(text_asset.dvb_string,ad_asset->asset_data.text_asset_data,EPGE_ADS_MAX_TEXT_LENGTH);
                     text_asset.dvb_charset= determineUnicodePageEx(text_asset.dvb_string);
                     NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jni_ad_asset->jTextAsset,&text_asset);
                     ret = JNI_OK;
                     break;

                case EPGADS_ASSET_TYPE_IMAGE:
                     jTempURL = JavaStringFromCByteArray(env,ad_asset->asset_data.image_asset_path);
                     jni_ad_asset = (JNI_AD_ASSET *)GET_OBJPTR(env, jObjAdAsset);
                     if(jni_ad_asset != NULL)
                     {
                        jni_ad_asset->jImageAsset = jTempURL;
                     }
                     ret = JNI_OK;
                     break;

                case EPGADS_ASSET_TYPE_VIDEO:
                     jTempURL = JavaStringFromCByteArray(env,ad_asset->asset_data.video_asset_path);
                     jni_ad_asset = (JNI_AD_ASSET *)GET_OBJPTR(env, jObjAdAsset);
                     if(jni_ad_asset != NULL)
                     {
                        jni_ad_asset->jVideoAsset = jTempURL;
                     }
                     ret = JNI_OK;
                     break;

                default:
                    break;
            }
        }
    }
    return ret;
}

static jint DeSerialiseAdAsset(NatEnv* env,jobject jObjAdAsset, EPG_AD_ASSET_INFO* ad_asset)
{
    jint ret = JNI_ERROR;
    JNI_AD_ASSET*   jni_ad_asset = NULL;

    if(jObjAdAsset !=0 && ad_asset != NULL)
    {
        jni_ad_asset = (JNI_AD_ASSET *)GET_OBJPTR(env, jObjAdAsset);

        if(jni_ad_asset != NULL)
        {
            ad_asset->asset_type = jni_ad_asset->jAssetType;
            ad_asset->zone_id = jni_ad_asset->jZoneID;
            ad_asset->campaign_id = jni_ad_asset->jCampaignID;
            ad_asset->asset_id = jni_ad_asset->jAssetID;
            ad_asset->duration = jni_ad_asset->jDuration;

            /*
             * Empty string is passed with valid address to JavaByteArrayFromCByteArray
             * Allocates memory for '\0' char and returns valid address
             */
            if(jni_ad_asset->jLink != 0)
            {
                JavaByteArrayToCUBYTEArray(env, jni_ad_asset->jLink,ad_asset->link,EPGE_ADS_MAX_LINKAGE_LENGTH);
            }

            switch(jni_ad_asset->jAssetType)
            {
                case EPGADS_ASSET_TYPE_TEXT:
                    ret = JNI_OK; /* Currently this text string is not deserialized.... need to do it if required in future*/
                    break;

                case EPGADS_ASSET_TYPE_IMAGE:
                    JavaStringToCUBYTEArray(env, jni_ad_asset->jImageAsset,ad_asset->asset_data.image_asset_path,EPGE_ADS_MAX_IMAGE_FILENAME_LENGTH);
                    ret = JNI_OK;
                    break;

                case EPGADS_ASSET_TYPE_VIDEO:
                    JavaStringToCUBYTEArray(env, jni_ad_asset->jVideoAsset,ad_asset->asset_data.video_asset_path,EPGE_ADS_MAX_VIDEO_FILENAME_LENGTH);
                    ret = JNI_OK;
                    break;

                default:
                    break;
            }
        }
    }
    return ret;
}


static jint
    SerialiseAdAssetList(NatEnv *env, jobjectArray jObjArrayAdAssetList, jint jStartIdx,
        jint jNumAds,  EPG_AD_ASSET_LIST *ad_asset_list)
{
    jint ret = JNI_ERROR;
    UBYTE ad_idx = 0;
    jobject ad_asset_list_element = 0;

    if(jObjArrayAdAssetList != 0)
    {
        ret = JNI_OK;
        for(ad_idx  = 0; (ad_idx < jNumAds) && (ret == JNI_OK); ad_idx++)
        {
            ad_asset_list_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayAdAssetList, ad_idx);

            if(ad_asset_list_element != 0)
            {
                ret = SerialiseAdAsset(env,ad_asset_list_element,&ad_asset_list->ad_asset_info[ad_idx]);
            }
            else
            {
                ret = JNI_ERROR;
                break;
            }
        }
    }
    return ret;
}

/* Shutdown function for epgads module */
void
    com_nds_core_epg_epgads_shutdown(void)
    {
        f_adAcquisitionStatusCallbackObj    = 0;
        f_AdAcquisitionStatusCallbackMeth   = NULL;
        f_autoAdCallbackObj           = 0;
        f_autoAdCallbackMeth          = NULL;
        ENGAPIEPGADSRegisterAdAcquistionHandler(NULL);
        ENGAPIEPGADSRegisterAutoAdHandler(NULL);
    }

