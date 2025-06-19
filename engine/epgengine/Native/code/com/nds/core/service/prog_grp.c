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
*  Project Name        :  VOD over IP
*  Task/Module Name    :  VM native methods
*  File Name           :  prog_grp.c
*  Author              :  Vinod Kumar Mishra
*  Originated          :
*
*  Description         :  vod over IP programGroup, native support
*                      :
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apirtc.h"
#include "apisvm.h"
#include "apisienq.h"
#include "nat.h"
#include "apicagen.h"
#include "appmgr.h"
#include "hditype.h"
#include "group.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_PROGGRP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/************************************************************************************/
#define OP_ID_NAT_GET_PROGRAM_LIST (1)

/* Least significant nibble of a number, this value is used to calculate genre and subGenre from integer value */
#define LEAST_SIGNIFICANT_NIBBLE    (0x0000000F)
#define BITS_IN_A_NIBBLE            (4)
#define ALL_SUB_GENRE               (-1)

/* Content rating's (UBYTE) bit number which stores is_ppv_flag (whether it is ppv only or not) */
#define CONTENT_BIT_IS_PPV_FLAG     (0x80)

/*
 * A macro to determine  if the  given character is a DVB string prefix
 * valid DVB prefixes are 0x01 - 0x1F, 0x9F is a NDS prefix to identify
 * Hebrew string that has been reversed.
 */
#define DVB_PREFIX(A) (UBYTE)( (((UBYTE)A>(UBYTE)0x1F) && ((UBYTE)A != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)A)
static void   GetAssetID(NatEnv* env, JNI_ASSET *ref_asset);
static void   GetSynopsis(NatEnv* env, JNI_ASSET *ref_asset);

/******************************************************************************************/
 static void   CopyEventInfoFromCStuctToJavaObj(NatEnv* env,
                                            APPMGR_IP_CATALOG_SORT_TYPE sort_type,
                                            JNI_ASSET* java_asset,
                                            const APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE* event_program);
 static void   FillTitleStringNSortStrIndex(NatEnv* env, UBYTE *in_data, USHORT in_len, JNI_ASSET* java_asset);
 static void   ConvertJavaAssetToEventRef(SERIES_EVENT_REF* location, const JNI_ASSET* ref_asset);
 static UBYTE* GetSortString(NatEnv* env,JNI_PROGRAM_GROUP_REF cthis);

/******************************************************************************
 * Function    :   Java_com_nds_core_service_ProgramGroup_nativeMethod
 *
 * Description :   Get program group from Core.
 *                 This function will access private variables of ProgramGroup class of java and
 *                 gets the program list first by API call, then copies program   data into
 *                 private AssetList array of ProgramGroup object of java.
 *
 * Parameters  :
 *                 VOID*         :   IN  :   Java Environment.
 *                 JOBJECT       :   IN  :   This object reference.
 *                 JINT          :   IN  :   Operation Id of this native method
 *                 JOBJECTARRAY  :   IN  :   Argument list.
 *
 * Returns     :   OK            : Success
 *
 *******************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_service_ProgramGroup_nativeMethod(NatEnv* env, jobject jthis, jint opId, jobjectArray argList)
{
    STATUS  status = FEATURE_NOT_SUPPORTED;

    EPGE_ENTRY_DBG(("service_ProgramGroup_nativeMethod "));

    switch(opId)
    {
        case OP_ID_NAT_GET_PROGRAM_LIST:
        {
            /* UBYTE              title_match_len         = 0;*/
            UBYTE*             title_match_string      = NULL;
            int                i                       = 0;

            SERIES_EVENT_REF   location                = {0};
            UBYTE              max_events              = 0;
            UBYTE              filter_genre            = 0;

            /* BOOLEAN            filter_by_sub_genre     = FALSE;*/
            JNI_ASSET_REF         ref_asset               = NULLVAL;
            JNI_ASSET_REF temp_asset              = NULLVAL;
			JNI_ASSET jniasset  = {0};
            jobjectArray pAsset                  = 0;
            UBYTE              out_obj_arr_size        = 0;

            JNI_PROGRAM_GROUP_REF cthis             = NULLVAL;
	     	jint sub_genre = 0;
	     	JNI_ASSET temp_ref_asset = {0};

			APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST_DATA data = {{{0},0},NULL,0};
            cthis = (JNI_PROGRAM_GROUP_REF)NAT_GET_OBJREF(env, jthis);
            if((NAT_GET_INT(env, cthis,MaxNoOfProgramEntries)) >0)
            {
                /* Converting reference asset object to native format */
                ref_asset = (JNI_ASSET_REF)NAT_GET_OBJREF(env, (NAT_GET_OBJECT(env, cthis, refLocation, "Lcom/nds/core/vod/Asset;"))); // TODO: confirm the signature!!!

                temp_ref_asset.ndsDate = NAT_GET_INT(env, ref_asset, ndsDate);
                temp_ref_asset.ndsTime = NAT_GET_INT(env, ref_asset, ndsTime);
                temp_ref_asset.eventID = NAT_GET_INT(env, ref_asset, eventID);
                temp_ref_asset.originalNetworkID = NAT_GET_INT(env, ref_asset, originalNetworkID);
                temp_ref_asset.serviceID = NAT_GET_INT(env, ref_asset, serviceID);
                temp_ref_asset.transportStreamID = NAT_GET_INT(env, ref_asset, transportStreamID);
                /* Create event reference from refAsset */
                ConvertJavaAssetToEventRef(&location, &temp_ref_asset);
                /* SORT STRING YET TO COMPLETE */
                title_match_string = GetSortString(env,cthis);
                title_match_string = RemoveLanguageCode(title_match_string);
                /* title_match_len   = (UBYTE)strlen((char*)title_match_string); */
                /* Get max_events required */
                max_events = (UBYTE)(NAT_GET_INT(env, cthis, MaxNoOfProgramEntries));

                /*
                 * program Group filter_genre:
                 * For this I am taking last nibble of subGenre and
                 * adding it to last nibble from right of filter_genre;
                 * and taking last nibble of genre and
                 * adding it to filter_genre after shifting it to second last nibble from right
                 */
                sub_genre = NAT_GET_INT(env, cthis, subGenre);
		  filter_genre = (UBYTE)(sub_genre & LEAST_SIGNIFICANT_NIBBLE);
                 filter_genre |= (UBYTE)(((NAT_GET_INT(env, cthis, genre)) & LEAST_SIGNIFICANT_NIBBLE) << BITS_IN_A_NIBBLE);  // TODO: typecastin frm jint to UBYTE!!!
                /*
                if (cthis->subGenre != ALL_SUB_GENRE)
                {
                    filter_by_sub_genre = TRUE;
                }
                */
#ifdef _WIN32
                first_event_search  = ((NAT_GET_INT(env, cthis, newProgramGroup)) == 1 ? TRUE :FALSE);
		  all_event_data_sent = ((NAT_GET_INT(env, cthis, gotNull)) == 1 ? TRUE : FALSE);
#endif /* _WIN32 */
                data.response = (APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE*)APIMalloc(max_events*sizeof(APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE));
                if(data.response != NULL)
                {
                    data.max_entries = max_events;
                    data.request.event_id                  = location.event_id;
                    data.request.original_network_id       = location.original_network_id;
                    data.request.service_id                = location.service_id;
                    data.request.transport_stream_id       = location.transport_stream_id;
                    data.request.direction                 = (APPMGR_SEARCH_DIRECTION)(NAT_GET_INT(env, cthis, direction));
                    if(ref_asset != NULLVAL)
                    {
                        data.request.episode_number        =  (USHORT)(NAT_GET_INT(env, ref_asset, episodeNumber));
                    }
                    else
                    {
                        data.request.episode_number        = (USHORT)(NAT_GET_INT(env, cthis, episodeNumber));
                    }
                    strcpy((char *)data.request.event_title,(const char *)title_match_string);
		     		data.request.group_id         =   (USHORT)(NAT_GET_INT(env, cthis, programGroupId));
                    data.request.group_type       =   (APPMGR_PROGRAM_GROUP_TYPE)(NAT_GET_INT(env, cthis, programGroupType));
                    data.request.content_filter   =   (APPMGR_CONTENT_DELIVERY_FILTER)(NAT_GET_INT(env, cthis, contentFilter));
                    data.request.include_current  =   (BOOLEAN)(NAT_GET_INT(env, cthis, includeCurrent));



                   EPGE_DBG(("service_ProgramGroup_nativeMethod -> mx_ent = %d, evnt_id = %d, ori_nw_id = %d, serv_id = %d, trans_stream_id = %d, dir = %d",data.max_entries,
                                    data.request.event_id,
                                    data.request.original_network_id,
                                    data.request.service_id,
                                    data.request.transport_stream_id,
                                    data.request.direction));
                   EPGE_DBG(("service_ProgramGroup_nativeMethod -> evnt_tit = 0x%x, grp_id  = %d, grp_type = %d, cont_fil = %d, inc_cur = %d, epis_num = %d",data.request.event_title,
                                    data.request.group_id,
                                    data.request.group_type,
                                    data.request.content_filter,
                                    data.request.include_current,
                                    data.request.episode_number));

                    status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST, (void*)&data);
                    if(status == OK)
                    {
                        BYTE max_entries = (BYTE)(data.max_entries);
                        if( max_entries >= 0)
                        {
							NAT_SET_INT(env, cthis, receivedNumberOfPrograms, data.max_entries);
							pAsset = NAT_GET_OBJECT(env, cthis, assetList, "[Lcom/nds/core/vod/Asset;");
                            /* Getting output object array size */
							out_obj_arr_size = (UBYTE)NAT_GET_ARRAY_LEN(env, pAsset);
                           EPGE_DBG(("service_ProgramGroup_nativeMethod -> status = %d, maxNumberOfProgram = %d, out_obj_arr_size = %d ",
                                status, (NAT_GET_INT(env, cthis, receivedNumberOfPrograms)), out_obj_arr_size ));

                            for(i=0;i<data.max_entries && i<out_obj_arr_size;i++)
                            {
                                /* Typecasting object pointer by local c structure */

				   				temp_asset = (JNI_ASSET_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, pAsset, i));

                                if(temp_asset != NULLVAL)
                                {
									CopyEventInfoFromCStuctToJavaObj(env, (APPMGR_IP_CATALOG_SORT_TYPE)(NAT_GET_INT(env, cthis, sortType)),
																	&jniasset , &(data.response[i]));
                                    GetAssetID(env,&jniasset );
                                    GetSynopsis(env,&jniasset );

								     temp_asset = (JNI_ASSET_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, pAsset, i));
                                     NAT_SET_INT(env, temp_asset, duration, jniasset.duration);
                                     NAT_SET_INT(env, temp_asset, genre, jniasset.genre);
                                     NAT_SET_INT(env, temp_asset, subGenre, jniasset.subGenre);
                                     NAT_SET_INT(env, temp_asset, userNibbles, jniasset.userNibbles);
                                     NAT_SET_INT(env, temp_asset, parentalRating, jniasset.parentalRating);
                                     NAT_SET_INT(env, temp_asset, eventID, jniasset.eventID);
                                     NAT_SET_INT(env, temp_asset, serviceID, jniasset.serviceID);
                                     NAT_SET_INT(env, temp_asset, transportStreamID, jniasset.transportStreamID);
                                     NAT_SET_INT(env, temp_asset, originalNetworkID, jniasset.originalNetworkID);
                                     NAT_SET_INT(env, temp_asset, ndsTime, jniasset.ndsTime);
                                     NAT_SET_INT(env, temp_asset, ndsDate, jniasset.ndsDate);
                                     NAT_SET_BOOLEAN(env, temp_asset, ppv, jniasset.ppv);
                                     NAT_SET_INT(env, temp_asset, episodeNumber, jniasset.episodeNumber);
                                     NAT_SET_INT(env, temp_asset, sortStringEndIndex, jniasset.sortStringEndIndex);
                                     NAT_SET_OBJECT(env, temp_asset, title, "Ljava/lang/String;", jniasset.title);
				                     NAT_SET_OBJECT(env, temp_asset, assetID, "Ljava/lang/String;", jniasset.assetID);
	                                 NAT_SET_OBJECT(env, temp_asset, synopsis, "Ljava/lang/String;", jniasset.synopsis);
                                }
                            }
                        }
                    }
                    APIFree(data.response);
                }
            }
        }
        break;
    default :
        break;
    }

    EPGE_EXIT_DBG(("service_ProgramGroup_nativeMethod "));

    return convertStatusToJniErrorCodeForSeries(status);
}


/******************************************************************************
 *
 * Function    :   GetSynopsis
 *
 * Description :   Get Asset ID of VOD event from Core.
 *                      This function will access private variables of Asset class of java and then
 *                      gets the synopsis first by API call, then copies string data into
 *                      private java String of Asset object of java.
 *
 * Parameters  :   VOID*       :   IN  :
 *                 JNI_ASSET*  :   IN  :   this object reference
 *
 * Returns     :   VOID
 *
 *******************************************************************************/
static void GetSynopsis(NatEnv* env, JNI_ASSET *ref_asset)
{
    STATUS                               status;
    SERIES_EVENT_REF                     location;
    USHORT                               synopsis_len    = 0;
    APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA data = {0};

    EPGE_ENTRY_DBG(("GetSynopsis "));

    /* Create event reference from refAsset */
    ConvertJavaAssetToEventRef(&location, ref_asset);

    /* We will use tempStringBuffer as output buffer, putting its size as required size */
    synopsis_len = MAX_STRING_BUFFER_SIZE;

    /* Create argument list data */
    data.event_id                  = location.event_id;
    data.service_id                = location.service_id;
    data.transport_stream_id       = location.transport_stream_id;
    data.original_network_id       = location.original_network_id;
    data.synopsis                  = tempStringBuffer;
    data.synopsis_len              = &synopsis_len;

    /* Call API to get synopsis */
    status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_SYNOPSIS, (void*)&data);

    if (status == OK)
    {
        /* If API is successful then create java string object with synopsis */
        ref_asset->synopsis = allocateJavaStringFromDVBString(env, (u8 *)tempStringBuffer);
    }

    EPGE_DBG(("GetSynopsis -> evnt_id = %d, serv_id = %d, trans_stream_id = %d, orig_nw_id = %d, synop = 0x%x, synop_len = %d",
                                    data.event_id,
                                    data.service_id,
                                    data.transport_stream_id,
                                    data.original_network_id,
                                    tempStringBuffer,
                                    *(data.synopsis_len)));

    EPGE_EXIT_DBG(("GetSynopsis "));

    return;
}
/******************************************************************************
 *
 * Function    :   GetAssetID
 *
 * Description :   Get the Synopsis of VOD event from Core.
 *                      This function will access private variables of Asset class of java and then
 *                      gets the asset_id first by API call, then copies string data into
 *                      private java String of Asset object of java.
 *
 * Parameters  :   VOID*          :   IN  :
 *                 JNI_ASSET*     :   IN  :   this object reference
 *
 * Returns     :   VOID
 *
 *******************************************************************************/
static void GetAssetID(NatEnv* env, JNI_ASSET *ref_asset)
{
    STATUS                     status;
    SERIES_EVENT_REF   location;
    USHORT                   assetid_len = 0;
    APPMGR_CB_IPPLAYER_GET_ASSETID_DATA data = {0};

    EPGE_ENTRY_DBG(("GetAssetID "));

    /* Create event reference from refAsset */
    ConvertJavaAssetToEventRef(&location, ref_asset);

    /* We will use tempStringBuffer as output buffer, putting its size as required size */
    assetid_len = MAX_STRING_BUFFER_SIZE;

    /* Create argument list data */
    data.event_id                  = location.event_id;
    data.service_id                = location.service_id;
    data.transport_stream_id       = location.transport_stream_id;
    data.original_network_id       = location.original_network_id;
    data.assetID                   = tempStringBuffer;
    data.assetID_len               = &assetid_len;

    /* Call API to get asset_id */
    status = APPMGRInvokeOperation(APPMGR_CB_IPPLAYER_GET_ASSETID, (void*)&data);

    if (status == OK)
    {
        /* If API is successful then create java string object with asset_id */
        /*ref_asset->assetID = create_string_constant((Globals *)env, (i32)assetid_len, (u8*)tempStringBuffer);*/
        ref_asset->assetID = NAT_NEW_STRING(env, tempStringBuffer, assetid_len);
    }

    EPGE_DBG(("GetAssetID -> event_id = %d, service_id = %d, transp_stream_id = %d, org_nw_id = %d, assetID = 0x%x, assetID_len = %d",
                                    data.event_id,
                                    data.service_id,
                                    data.transport_stream_id,
                                    data.original_network_id,
                                    tempStringBuffer,
                                    *(data.assetID_len)));
    EPGE_EXIT_DBG(("GetAssetID "));

    return;
}

/******************************************************************************
 *
 * Function    :   CopyEventInfoFromCStuctToJavaObj
 *
 * Description :
 *
 * Parameters  :
 *
 * Returns     :   void
 *
 ********************************************************************************/

static void CopyEventInfoFromCStuctToJavaObj(NatEnv* env, APPMGR_IP_CATALOG_SORT_TYPE sort_type,
                                             JNI_ASSET* java_asset,
                                             const APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE* event_program)
{
    EPGE_ENTRY_DBG(("CopyEventInfoFromCStuctToJavaObj "));

    java_asset->duration            = (jint)event_program->duration;
    java_asset->genre               = (jint)((jint)event_program->event_genre >> BITS_IN_A_NIBBLE);         /* Higher nibble */
    java_asset->subGenre            = (jint)((jint)event_program->event_genre & LEAST_SIGNIFICANT_NIBBLE);  /* Lower nibble */
    java_asset->userNibbles         = (jint)(event_program->event_content);
    java_asset->parentalRating      = (jint)(event_program->event_rating);
    java_asset->eventID             = (jint)(event_program->event_id);
    java_asset->serviceID           = (jint)(event_program->service_id);
    java_asset->transportStreamID   = (jint)(event_program->transport_stream_id);
    java_asset->originalNetworkID   = (jint)(event_program->original_network_id);
    java_asset->ndsTime             = (jint)(event_program->start_date_time.mutc);
    java_asset->ndsDate             = (jint)(event_program->start_date_time.mjd);
    java_asset->ppv                 = (jboolean)((event_program->event_content & CONTENT_BIT_IS_PPV_FLAG)? NAT_TRUE: NAT_FALSE);
    java_asset->episodeNumber       = (jint)event_program->episode_number;
    FillTitleStringNSortStrIndex(env, (UBYTE*)event_program->event_title, (USHORT)strlen((char*)(event_program->event_title)), java_asset);

    EPGE_EXIT_DBG(("CopyEventInfoFromCStuctToJavaObj "));
}
/******************************************************************************
 * Function    :   FillTitleStringNSortStrIndex
 *
 * Description :   Removes emphasis code from title string
 *                 and create java string to put in java Asset object
 *                 and calculates sort_string start/end index
 *
 * Parameters  :
 *                 UBYTE*     : IN      :   input data string
 *                 UBYTE*     : OUT     :   output data string after removing emphasis code
 *                 JNI_ASSET* : IN/OUT  :   java asset object
 *
 * Returns     :   void
 *
 *******************************************************************************/
static void FillTitleStringNSortStrIndex(NatEnv* env, UBYTE *in_data, USHORT in_len, JNI_ASSET* java_asset)
{
    USHORT in_index    = 0;
    USHORT out_index   = 0;
    UBYTE   dvb_pre    = 0;

    EPGE_ENTRY_DBG(("FillTitleStringNSortStrIndex "));

    dvb_pre = DVB_PREFIX(in_data[0]);
    for (; (in_index < in_len) && (out_index < MAX_STRING_BUFFER_SIZE); in_index++)
    {

            /* For any other character simply copy to title string */
            tempStringBuffer[out_index++] = in_data[in_index];

    }
     java_asset->sortStringEndIndex = out_index;

    /* Put null character at the end */
    if (out_index < MAX_STRING_BUFFER_SIZE)
    {
        tempStringBuffer[out_index++] = 0;
    }
    if ((dvb_pre == DVB_UNICODE_PRE) && (out_index < MAX_STRING_BUFFER_SIZE))
    {
        tempStringBuffer[out_index] = 0;
    }
    /* Create string object for title */
    java_asset->title = allocateJavaStringFromDVBString(env, (u8 *)tempStringBuffer);

    EPGE_DBG(("FillTitleStringNSortStrIndex -> java_asset->title = 0x%x ", tempStringBuffer));

    EPGE_EXIT_DBG(("FillTitleStringNSortStrIndex "));

    return;
}
/******************************************************************************
 *
 * Function    :   GetSortString
 *
 * Description :
 *
 * Parameters  :
 *
 * Returns     :
 *
 ********************************************************************************/
static UBYTE *GetSortString(NatEnv* env, JNI_PROGRAM_GROUP_REF cthis)
{
    UBYTE        *sort_string    = NULL;
    JNI_ASSET_REF ref_asset      = NULLVAL;

    USHORT       sort_string_len = 0;
    USHORT       title_len       = 0;

    u16          dvbCharset      = 0;
    jchar        *jtitle         = NULL;
    i16          ret             = -1;

    EPGE_ENTRY_DBG(("GetSortString "));

    /* Converting reference asset object to native format */
	ref_asset = (JNI_ASSET_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, cthis, refLocation, "Lcom/nds/core/vod/Asset;"));
    if(((NAT_GET_INT(env, cthis, sortType)) == APPMGR_SORT_A_Z) && !(BOOLEAN)(NAT_GET_INT(env, cthis, newProgramGroup)))
    {
        jstring local_title = NAT_GET_OBJECT(env, ref_asset, title, "Ljava/lang/String;");
        /* Check whether jtitle_match_string is NULL or empty */
        if ( !NAT_IS_JSTRING_NULL_OR_EMPTY(env, local_title))
        {
            title_len        = (USHORT)NAT_GET_STRING_LEN(env, local_title);
            jtitle             = NAT_GET_STRING_CHARS(env, local_title);
            if(jtitle != NULL)
            {
            dvbCharset   = determineDVBCharset((u16 *)jtitle, title_len);


                sort_string_len = (USHORT)(((NAT_GET_INT(env, ref_asset, sortStringEndIndex)) - (NAT_GET_INT(env, ref_asset, sortStringStartIndex))) +1);
            ret = convertJavaUnicodeToDVB(sort_string_len, dvbCharset,
                                              &jtitle[(NAT_GET_INT(env, ref_asset, sortStringStartIndex))],
                                          (u8 *)tempStringBuffer,
                                          MAX_STRING_BUFFER_SIZE);
            sort_string = (UBYTE*)tempStringBuffer;

            if (ret != OK)
            {
                /* If string is ansi then sbove function will fail, so collapse the java string */
                    CollapseJavaStringToANSI(env, local_title);



                /* Get the pointer of sort_string */
                    sort_string = (UBYTE *)(&tempStringBuffer[NAT_GET_INT(env, ref_asset, sortStringStartIndex)]);
                }
                NAT_RELEASE_STRING_CHARS(env, local_title, jtitle);
            }
            else
            {
                EPGE_DBG(("GetSortString -> NAT_GET_STRING_CHARS failed "));
            }
        }
        else
        {
            /* If string_match is empty */
            tempStringBuffer[0] = 0;
            sort_string = (UBYTE*)tempStringBuffer;
        }
    }
    else
    {
        if ( !NAT_IS_JSTRING_NULL_OR_EMPTY( env,  NAT_GET_OBJECT(env, cthis, titleSortString, "Ljava/lang/String;")))
        {
            jstring local_progGroupName = NAT_GET_OBJECT(env, cthis, progGroupName, "Ljava/lang/String;");
            title_len = (USHORT)NAT_GET_STRING_LEN(env, local_progGroupName);
            jtitle = NAT_GET_STRING_CHARS(env, local_progGroupName);
            if(jtitle != NULL)
            {
            dvbCharset = determineDVBCharset((u16 *)jtitle, title_len);
            ret = convertJavaUnicodeToDVB(title_len, dvbCharset, jtitle, (u8 *)tempStringBuffer, MAX_STRING_BUFFER_SIZE);
            if (ret != OK)
            {
                /* If string is ansi then sbove function will fail, so collapse the java string */
                    CollapseJavaStringToANSI(env, local_progGroupName);
            }
            sort_string = (UBYTE*)tempStringBuffer;
                NAT_RELEASE_STRING_CHARS(env, local_progGroupName, jtitle);
            }
            else
            {
                EPGE_DBG(("GetSortString -> NAT_GET_STRING_CHARS failed "));
            }
        }
        else
        {
        /* If string_match is empty */
        tempStringBuffer[0] = 0;
        sort_string = (UBYTE*)tempStringBuffer;
        }
    }

    EPGE_DBG(("GetSortString -> sort_string = 0x%x ", tempStringBuffer));

    EPGE_EXIT_DBG(("GetSortString "));

    return sort_string;
}
/******************************************************************************
 * Function    :   ConvertJavaAssetToEventRef
 *
 * Description :   Converts java asset object to native vod reference structure variable.
 *                 This function is to use in this file only. So, we assume location (VOD_EVENT_REF)
 *                 parameter should not be NULL.
 *
 * Parameters  :   APPMGR_VOD_EVENT_REF*  :   OUT :   native vod reference
 *                 JNI_ASSET*             :   IN  :   this object reference
 *
 *   Returns   :   VOID
 *
 *******************************************************************************/
static void ConvertJavaAssetToEventRef(SERIES_EVENT_REF* location, const JNI_ASSET* ref_asset)
{
    EPGE_ENTRY_DBG(("ConvertJavaAssetToEventRef "));

    if (ref_asset != NULL)
    {
        location->start_date_time.mjd  = (USHORT)ref_asset->ndsDate;
        location->start_date_time.mutc = (ULONG)ref_asset->ndsTime;
        location->event_id             = (USHORT)ref_asset->eventID;
        location->original_network_id  = (USHORT)ref_asset->originalNetworkID;
        location->service_id           = (USHORT)ref_asset->serviceID;
        location->transport_stream_id  = (USHORT)ref_asset->transportStreamID;
    }
    else
    {
#ifdef WIN32
        memset(location, 0, sizeof(SERIES_EVENT_REF));
#else
        location->event_id             = 0;
        location->service_id           = DEFAULT_SERVICE_ID;
        location->transport_stream_id  = DEFAULT_TR_STREAM_ID;
        location->original_network_id  = DEFAULT_ORIGINAL_NETWORK_ID;
        APIGetUtcNdsCurrentTime(&(location->start_date_time));
        location->start_date_time.mjd += 365; /* Start date one year later */
        location->start_date_time.mutc = 0;
#endif /* WIN32 */
    }

    EPGE_EXIT_DBG(("ConvertJavaAssetToEventRef "));

    return;
}
