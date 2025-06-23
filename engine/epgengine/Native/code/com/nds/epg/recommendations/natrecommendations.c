/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Recommendation Module                 *
*  File Name           :  natrecommendations.c                                 *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  JNI module to deal with Recommendations             *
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

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "natrecommendations.h"
#include "natutil.h"
#include "jni.h"
#include "recommendations.h"

/******************
*                  *
******************/
static jint  SerialiseSwimlaneList(NatEnv *env, jobjectArray jObjArraySwimlaneList, jint jStartIdx,
        jint jNumSwimlanes,  OWR_SWIMLANE_LIST *swimlane_list);
static jint  SerialiseSwimlaneItemList(NatEnv *env, jobjectArray jObjArraySwimlaneItemList, jint jStartIdx,
        jint jNumSwimlaneItems, OWR_SWIMLANE_ITEM_LIST *swimlane_item_list);
static jint SerialiseChannelRecommendationAsset(NatEnv* env,jobject jObjRecAsset, SWIMLANE_ITEM_INFO *swimlane_item);
static jint SerialisePromotionAsset(NatEnv* env,jobject jObjPromoAsset, SWIMLANE_ITEM_INFO* swimlane_item);

NATEXPORT jint NATCALL NATRECOMMENDATIONS_natGetNumofSwimlanes(NatEnv *env, jclass thisClass)
{
    jint no_of_swimlanes = 0;

    no_of_swimlanes = ENGAPIOWRGetNumberofSwimlanes();

    if (!((no_of_swimlanes > 0) && (ENGAPIIsMinPosterPercentageDownloadedForOWR() == TRUE)))
    {
            no_of_swimlanes = 0;
    }
    return no_of_swimlanes;
}

NATEXPORT jint NATCALL NATRECOMMENDATIONS_natGetSwimlaneList(NatEnv *env, jclass thisClass,jobjectArray jObjArraySwimlaneList, jint jStartIdx, jint jNumSwimlanes)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    OWR_SWIMLANE_LIST swimlane_list = {0};

    swimlane_list.swimlane_list_size = jNumSwimlanes;
    swimlane_list.swimlane_info = (SWIMLANE_INFO*) APIMalloc((jNumSwimlanes)*sizeof(SWIMLANE_INFO));

    if(swimlane_list.swimlane_info != NULL)
    {
        memset(swimlane_list.swimlane_info,0,(jNumSwimlanes)*sizeof(SWIMLANE_INFO));
        status = ENGAPIOWRGetSwimlaneList(&swimlane_list);
        if(status == OK)
        {
            ret = SerialiseSwimlaneList(env,jObjArraySwimlaneList,jStartIdx,jNumSwimlanes,&swimlane_list);
            
        }
        APIFree(swimlane_list.swimlane_info);
    }

    return ret;
}

NATEXPORT jintArray NATCALL NATRECOMMENDATIONS_natCreateSwimlaneItemList(NatEnv *env, jclass thisClass,jint jSwimlaneID)
{
        jintArray           ret                 = 0;
        STATUS              status              = ERROR;
        OWR_SWIMLANE_ITEM_LIST swimlane_item_list = {0};
        USHORT              max_swimlane_item_list[255]   = {0};

        swimlane_item_list.swimlane_id = (ULONG)jSwimlaneID;
        status = ENGAPIOWRCreateSwimlaneItemList(&swimlane_item_list);
        if(status == OK)
        {
            USHORT item_idx = 0;
            for(item_idx=0; item_idx<swimlane_item_list.swimlane_item_list_size; item_idx++)
            {
                max_swimlane_item_list[item_idx] = swimlane_item_list.swimlane_item_info[item_idx].type;
            }

            ret = JavaIntArrayFromCShortArray(env, &(max_swimlane_item_list[0]), swimlane_item_list.swimlane_item_list_size);
        }

        return ret;

}

NATEXPORT jint NATCALL NATRECOMMENDATIONS_natGetSwimlaneItemList(NatEnv *env, jclass thisClass,jint jSwimlaneID,
                                        jobjectArray jObjArraySwimlaneItemList, jint jStartIdx, jint jNumSwimlaneItems)
{
    STATUS status = ERROR;
    jint ret = JNI_ERROR;
    OWR_SWIMLANE_ITEM_LIST swimlane_item_list = {0};

    swimlane_item_list.swimlane_id = (ULONG)jSwimlaneID;
    status = ENGAPIOWRCreateSwimlaneItemList(&swimlane_item_list);

    if(status == OK)
    {
        ret = SerialiseSwimlaneItemList(env,jObjArraySwimlaneItemList,jStartIdx,jNumSwimlaneItems,&swimlane_item_list);
    }
    return ret;
}

NATEXPORT jint NATCALL NATRECOMMENDATIONS_natDestroySwimlaneItemList(NatEnv *env, jobject thisClass, jint jSwimlaneID)
{
    ENGAPIOWRDestroySwimlaneItemList((ULONG)jSwimlaneID);

    return (jint)JNI_OK;
}

NATEXPORT jbyteArray NATCALL NATRECOMMENDATIONS_natGetMostViewedGenres(NatEnv *env, jclass thisClass, jint jFilterGenreValue,
            jint jNumItems, _in_ jboolean jIncludeFilterGenreValue)
{
    STATUS status = ERROR;
    UBYTE* genre_list = NULL;
    jbyteArray jRet = 0;
    UBYTE num_items = jNumItems;
    UBYTE include_filter_genre_value = jIncludeFilterGenreValue;
    genre_list = (UBYTE *)APIMalloc(num_items * sizeof (UBYTE));

    if (genre_list != NULL)
    {
        memset(genre_list, 0, sizeof(num_items * sizeof (UBYTE)));
        status = ENGAPIGetFilteredMostViewedGenres(jFilterGenreValue, include_filter_genre_value, &num_items, genre_list);

        if (status == OK)
        {
            jRet = JavaByteArrayFromCDataArray(env, genre_list, num_items);
        }

        APIFree(genre_list);
    }

    return jRet;
}

static jint  SerialiseSwimlaneList(NatEnv *env, jobjectArray jObjArraySwimlaneList, jint jStartIdx,
        jint jNumSwimlanes,  OWR_SWIMLANE_LIST *swimlane_list)
{
    jint ret = JNI_ERROR;
    UBYTE swimlane_idx = 0;
    jobject swimlane_list_element = 0;
    JNI_SWIMLANE_OBJREF jni_swimlane = NULL;
    jstring jtempString                = 0;
    jstring jtempLangCode              = 0;
    
    if(jObjArraySwimlaneList != 0)
    {
        ret = JNI_OK;
        for(swimlane_idx  = 0; (swimlane_idx < jNumSwimlanes) && (ret == JNI_OK); swimlane_idx++)
        {
            swimlane_list_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArraySwimlaneList, swimlane_idx);

            if(swimlane_list_element != 0)
            {
                jni_swimlane = (JNI_SWIMLANE_OBJREF)NAT_GET_OBJREF(env, swimlane_list_element);
                if(jni_swimlane != NULL)
                {
                    NAT_SET_INT(env, jni_swimlane, jType, swimlane_list->swimlane_info[swimlane_idx].type);
                    NAT_SET_INT(env, jni_swimlane, jId, swimlane_list->swimlane_info[swimlane_idx].id);

                    jtempString = JavaStringFromUTF8ByteArray(env, swimlane_list->swimlane_info[swimlane_idx].title);
                    jni_swimlane = (JNI_SWIMLANE_OBJREF)NAT_GET_OBJREF(env, swimlane_list_element);
                    if(jni_swimlane != NULL)
                    {
                        NAT_SET_OBJECT(env, jni_swimlane, jTitle, "Ljava/lang/String;", jtempString);
                    }
                    jtempLangCode = JavaStringFromCDataArray(env,swimlane_list->swimlane_info[swimlane_idx].lang_code.lang, sizeof(ISO639));
                    jni_swimlane = (JNI_SWIMLANE_OBJREF)NAT_GET_OBJREF(env, swimlane_list_element);
                    if(jni_swimlane != NULL)                    
                    {
                        NAT_SET_OBJECT(env, jni_swimlane, jTitleLanguageCode, "Ljava/lang/String;", jtempLangCode);
                    }
                }                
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

static jint
    SerialiseSwimlaneItemList(NatEnv *env, jobjectArray jObjArraySwimlaneItemList, jint jStartIdx,
        jint jNumSwimlaneItems, OWR_SWIMLANE_ITEM_LIST *swimlane_item_list)
{
    jint ret = JNI_ERROR;
    UBYTE swimlane_item_idx = 0;
    jobject swimlane_item_list_element = 0;
    JNI_SWIMLANE_ASSET_OBJREF jni_swimlane_item = NULL;
    DVB_STRING swimlane_title = {{0}};
    jint item_type = 0;
    
    if(jObjArraySwimlaneItemList != 0)
    {
        ret = JNI_OK;
        for(swimlane_item_idx  = 0; (swimlane_item_idx < jNumSwimlaneItems) && (ret == JNI_OK); swimlane_item_idx++)
        {
            swimlane_item_list_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArraySwimlaneItemList, swimlane_item_idx);

            if(swimlane_item_list_element != 0)
            {
                jni_swimlane_item = (JNI_SWIMLANE_ASSET_OBJREF)NAT_GET_OBJREF(env, swimlane_item_list_element);
                if(jni_swimlane_item != NULL)
                {
                    item_type = NAT_GET_INT(env,jni_swimlane_item,jType);
                    if(item_type == swimlane_item_list->swimlane_item_info[swimlane_item_idx].type)
                    {
                        NAT_SET_INT(env, jni_swimlane_item, jId, swimlane_item_list->swimlane_item_info[swimlane_item_idx].id);

                        if(item_type < OWR_SWIMLANE_ITEM_TYPE_RECOMMEDNDATION_EVENT)
                        {
                            ret = SerialiseChannelRecommendationAsset(env,NAT_GET_OBJECT(env,jni_swimlane_item,jAsset,"Lcom/nds/core/epg/recommendations/ChannelRecommendationAssetImpl;"),&swimlane_item_list->swimlane_item_info[swimlane_item_idx]); 
                        }
                        else if(item_type == OWR_SWIMLANE_ITEM_TYPE_PROMOTION)
                        {
                            ret = SerialisePromotionAsset(env,NAT_GET_OBJECT(env,jni_swimlane_item,jAsset,"Lcom/nds/core/epg/recommendations/PromotionAssetImpl;"),&swimlane_item_list->swimlane_item_info[swimlane_item_idx]); 
                        }
                        else
                        {
                            ret = JNI_ERROR;
                            break;
                        }                       
                    }
                    else
                    {
                        ret = JNI_ERROR;
                        break;
                    }
                }                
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

static jint SerialiseChannelRecommendationAsset(NatEnv* env,jobject jObjRecAsset, SWIMLANE_ITEM_INFO *swimlane_item)
{
    jint ret = JNI_ERROR;
    JNI_CHANNEL_RECOMMENDATION_ASSET_OBJREF jni_rec_asset = NULL;
    jbyteArray jTempLink = 0;
    jstring    jTempURL = 0;
        
    if(jObjRecAsset !=0 && swimlane_item != NULL)
    {
        jni_rec_asset = (JNI_CHANNEL_RECOMMENDATION_ASSET_OBJREF)NAT_GET_OBJREF(env, jObjRecAsset);

        if(jni_rec_asset != NULL)
        {
           
            NATLOCATOR_SerialiseLocatorFromEngineLocator(env,NAT_GET_OBJECT(env, jni_rec_asset, jLocator, "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),&swimlane_item->locator);
            
            jTempURL = JavaStringFromCByteArray(env,swimlane_item->image_path);
            jni_rec_asset = (JNI_CHANNEL_RECOMMENDATION_ASSET_OBJREF)NAT_GET_OBJREF(env, jObjRecAsset);
            if(jni_rec_asset != NULL)
            {
                NAT_SET_OBJECT(env, jni_rec_asset, jImagePath, "Ljava/lang/String;", jTempURL);             
            }

            if(swimlane_item->link[0] != 0)
            {                       
              
                jTempLink = JavaByteArrayFromCByteArray(env, swimlane_item->link);
                jni_rec_asset = (JNI_CHANNEL_RECOMMENDATION_ASSET_OBJREF)NAT_GET_OBJREF(env, jObjRecAsset);
                if(jni_rec_asset != NULL)
                {
                  NAT_SET_OBJECT(env, jni_rec_asset, jLink, "[B", jTempLink);                   
                }
            }
        ret = JNI_OK;
        }
    }
    
    return ret; 
}

static jint SerialisePromotionAsset(NatEnv* env,jobject jObjPromoAsset, SWIMLANE_ITEM_INFO* swimlane_item)
{
    jint ret = JNI_ERROR;
    JNI_PROMOTION_ASSET_OBJREF jni_promo_asset = NULL;
    jbyteArray jTempLink = 0;
    jstring    jTempURL = 0;

    if(jObjPromoAsset !=0 && swimlane_item != NULL)
    {
        jni_promo_asset = (JNI_PROMOTION_ASSET_OBJREF)NAT_GET_OBJREF(env, jObjPromoAsset);

        if(jni_promo_asset != NULL)
        {
           NAT_SET_INT(env, jni_promo_asset, jZoneID, swimlane_item->zone_id);
           NAT_SET_INT(env, jni_promo_asset, jCampaignID, swimlane_item->campaign_id);
           NAT_SET_INT(env, jni_promo_asset, jAssetID, swimlane_item->asset_id);

            jTempURL = JavaStringFromCByteArray(env,swimlane_item->image_path);
            jni_promo_asset = (JNI_PROMOTION_ASSET_OBJREF)NAT_GET_OBJREF(env, jObjPromoAsset);
            if(jni_promo_asset != NULL)
            {
                NAT_SET_OBJECT(env, jni_promo_asset, jImagePath, "Ljava/lang/String;", jTempURL);
            }

            if(swimlane_item->link[0] != 0)
            {
                jTempLink = JavaByteArrayFromCByteArray(env, swimlane_item->link);
                jni_promo_asset = (JNI_PROMOTION_ASSET_OBJREF)NAT_GET_OBJREF(env, jObjPromoAsset);
                if(jni_promo_asset != NULL)
                {
                   NAT_SET_OBJECT(env, jni_promo_asset, jLink, "[B", jTempLink);    
                }
            }
        ret = JNI_OK;

        }
    }   
    return ret; 
}
