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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for Global Search Module           *
*  File Name           :  gsutil.c                                            *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Utility interfaces used across all search types     *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#ifdef FEATURE_GLOBAL_SEARCH
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "gsa_types.h"
#include "gsa_api.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"
#include "gsutil.h"
#include "applog.h"
#include "cmc_util.h"
#include "parental.h"
#include "videoguard.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static GS_STATUS SetDVRBookingInfoList(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ DVR_FILTER_LIST *dvr_filter_list, _in_ GSA_SEARCH_SOURCE source_mask,
    _in_ GSA_DVR_BOOKING_INFO_LIST *booking_info_list);

static GS_STATUS SetContentClassificationListParam(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ DVR_FILTER_LIST *dvr_filter_list, _in_ GSA_SEARCH_SOURCE source_mask,
    _in_out_ GSA_CONTENT_CLASSIFICATION_TYPE_LIST *content_classification);

static GS_STATUS SetClassificationTypeSearchParameter(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ DVR_FILTER_LIST *dvr_filter_list, _in_ GSA_SEARCH_SOURCE source_mask,
    _in_ GSA_CONTENT_CLASSIFICATION_TYPE_LIST *content_classification_list);

static void MapEventStatus(_in_ ULONG *event_status_mask,
    _out_ GSA_DVR_BOOKING_INFO **booking_info_elem);

static void MapClassificationType(_in_ ULONG filter_classifcation_type,
    _out_ GSA_CONTENT_CLASSIFICATION_TYPE *classification_type_list);

static GS_STATUS MapGSABookingInfoFromDVRFilter(_in_ DVR_FILTER *dvr_filter,
    _out_ GSA_DVR_BOOKING_INFO **booking_info_elem);

static void GetNumberOfGSABookingInfo(_in_ DVR_FILTER_LIST* dvr_filter_list, _out_ ULONG *num_of_values);

static void GetNumberOfClassificationTypes(_in_ DVR_FILTER_LIST* dvr_filter_list,
    _out_ ULONG *num_of_values);

#ifdef GLOBAL_SEARCH_DEBUG
static void PrintDVRFilterDebug(GSA_DVR_BOOKING_INFO_LIST *booking_info_list);
#endif

/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GSA_API_STATUS GSUTIL_FillParameterBag(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ GSA_PARAM_TYPE param_type, _in_ SEARCH_PARAM_DATA_TYPE data_type,
    _in_ GSA_SEARCH_SOURCE_MASK source_mask, _in_ GSA_PARAMETER_VALIDITY validity,
    _in_ void *param_data, _in_ ULONG data_size)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_OK;

    param_bag->params[param_bag->num_of_params].type = param_type;
    param_bag->params[param_bag->num_of_params].sources = source_mask;
    param_bag->params[param_bag->num_of_params].validity = validity;
    param_bag->params[param_bag->num_of_params].operator = GSA_PARAMETER_OPERATOR_NONE;

    switch (data_type)
    {
    case SEARCH_PARAM_DATA_TYPE_BYTE:
        param_bag->params[param_bag->num_of_params].data.int_value = *((UBYTE *) param_data);
        break;
    case SEARCH_PARAM_DATA_TYPE_SHORT:
        param_bag->params[param_bag->num_of_params].data.int_value = *((USHORT *) param_data);
        break;
    case SEARCH_PARAM_DATA_TYPE_INT:
        param_bag->params[param_bag->num_of_params].data.int_value = *((ULONG *) param_data);
        break;
    case SEARCH_PARAM_DATA_TYPE_SIGNED_INT:
        param_bag->params[param_bag->num_of_params].data.sign_int_value = *((LONG *) param_data);
        break;
    case SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM:
        param_bag->params[param_bag->num_of_params].data.string_data.string_type =
            GSA_STRING_TYPE_SYSTEM_STRING;
        param_bag->params[param_bag->num_of_params].data.string_data.string.system_string =
            (GSA_SYSTEM_STRING )(*((GSA_SYSTEM_STRING *)param_data));
        break;
    case SEARCH_PARAM_DATA_TYPE_AGGREGATE:
        param_bag->params[param_bag->num_of_params].data.aggr_data.pData = param_data;
        param_bag->params[param_bag->num_of_params].data.aggr_data.data_len = data_size;
        break;
    case SEARCH_PARAM_DATA_TYPE_PLAIN_STRING:
        param_bag->params[param_bag->num_of_params].data.string_data.string_type =
            GSA_STRING_TYPE_PLAIN_STRING;
        param_bag->params[param_bag->num_of_params].data.string_data.string.plain_string =
            (*((GSA_PLAIN_STRING *)param_data));
        break;
    default:
        EPGE_DBG(("GSUTIL_FillParameterBag: Invalid data type"));
        gsa_status = GSA_API_STATUS_NOT_OK;
        break;
    }

    if (gsa_status == GSA_API_STATUS_OK)
    {
        param_bag->num_of_params++;

        /* Instead of setting the parameters individually, we are setting the
         * parameters as chunks of SEARCH_MAX_PARAM_BAG_SIZE.
         */
        if (param_bag->num_of_params == SEARCH_MAX_PARAM_BAG_SIZE)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag->param_bag_handle,
                param_bag->params, param_bag->num_of_params);
            GSUTIL_ResetParameterBag(param_bag);
        }
    }
    else
    {
        param_bag->params[param_bag->num_of_params].type = 0;
        param_bag->params[param_bag->num_of_params].sources = 0;
        param_bag->params[param_bag->num_of_params].validity = 0;
        param_bag->params[param_bag->num_of_params].operator = 0;
    }
    EPGE_DBG(("GSUTIL_FillParameterBag: return status [%d]", gsa_status));
    return gsa_status;
}

void GSUTIL_ResetParameterBag(_in_ SEARCH_PARAM_BAG *param_bag)
{
    param_bag->num_of_params = 0;
    memset((void *)param_bag->params, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER) * SEARCH_MAX_PARAM_BAG_SIZE);
}

GSA_SEARCH_SOURCE GSUTIL_GetGSASourceMaskFromEngineSourceMask(ULONG source_mask)
{
    GSA_SEARCH_SOURCE gsa_source_mask = GSA_SEARCH_SOURCE_INVALID;

    if ((source_mask & SEARCH_SOURCE_ALL) == SEARCH_SOURCE_ALL)
    {
        gsa_source_mask = GSA_SEARCH_SOURCE_ALL;
    }
    else
    {
        gsa_source_mask = (GSA_SEARCH_SOURCE)source_mask;
    }

    EPGE_DBG(("GSUTIL_GetGSASourceMaskFromEngineSourceMask: Source Mask [0x%x]  GSA Source Mask = [0x%x]",
        source_mask, gsa_source_mask));

    return gsa_source_mask;
}

ULONG GSUTIL_GetEngineSourceMaskFromGSASourceMask(GSA_SEARCH_SOURCE source_mask)
{
    ULONG engine_source_mask = 0;

    if ((source_mask & GSA_SEARCH_SOURCE_ALL) == GSA_SEARCH_SOURCE_ALL)
    {
        engine_source_mask = SEARCH_SOURCE_ALL;
    }
    else
    {
        engine_source_mask = (ULONG)source_mask;
    }

    EPGE_DBG(("GSUTIL_GetEngineSourceMaskFromGSASourceMask: GSA Source Mask [0x%x]  Engine Source Mask = [0x%x]",
        source_mask, engine_source_mask));

    return engine_source_mask;
}

ULONG GSUTIL_GetGSASearchFieldFromEngineSearchField(_in_ ULONG search_field)
{
    ULONG gsa_search_field = 0;

    if ((search_field & SEARCH_FIELD_ALL) == SEARCH_FIELD_ALL)
    {
        gsa_search_field = GSA_SEARCH_STRING_FIELD_ALL;
    }
    else
    {
        if ((search_field & SEARCH_FIELD_DESCRIPTION) == SEARCH_FIELD_DESCRIPTION)
        {
            gsa_search_field |= GSA_SEARCH_STRING_FIELD_SYNOPSIS;
        }
        if (((search_field & SEARCH_FIELD_PERSON_FAMILY_NAME) == SEARCH_FIELD_PERSON_FAMILY_NAME) ||
            ((search_field & SEARCH_FIELD_PERSON_GIVEN_NAME) == SEARCH_FIELD_PERSON_GIVEN_NAME) ||
            ((search_field & SEARCH_FIELD_PERSON_TITLE) == SEARCH_FIELD_PERSON_TITLE) ||
            ((search_field & SEARCH_FIELD_TITLE) == SEARCH_FIELD_TITLE))
        {
            gsa_search_field |= GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        }
        if (((search_field & SEARCH_FIELD_CHARACTER_CREDIT) == SEARCH_FIELD_CHARACTER_CREDIT) ||
            ((search_field & SEARCH_FIELD_ORGANISATION_CREDIT) == SEARCH_FIELD_ORGANISATION_CREDIT))
        {
            gsa_search_field |= GSA_SEARCH_STRING_FIELD_CREDIT;
        }
        if ((search_field & SEARCH_FIELD_KEYWORDS) == SEARCH_FIELD_KEYWORDS)
        {
            gsa_search_field |= GSA_SEARCH_STRING_FIELD_KEYWORD;
        }
    }
    EPGE_DBG(("GSUTIL_GetGSASearchFieldFromEngineSearchField: Engine Search Field [0x%x] GSA Search Field: [0x%x]",
        search_field, gsa_search_field));
    return gsa_search_field;
}

/* this function need to be used to retrieves parameters from parambag. Depending
 upon the param type the output data will change. Hence the caller need to make sure.
 enough buffer is allocated for o/p data before calling this function. data_size is the
 expected size of the parameter that is going to be retrieved */
GS_STATUS GSUTIL_GetParameterFromParambag(_in_ GSA_PARAMETER_BAG param_bag,
    _in_ GSA_PARAM_TYPE param_type, _in_ GSA_SEARCH_SOURCE_MASK source,
    _in_out_ void *data, _in_ USHORT data_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER param_bag_param = {0};

    param_bag_param.type = param_type;
    param_bag_param.validity  = GSA_PARAMETER_INVALID;
    param_bag_param.sources = source;

    if ((GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW < param_type) &&
        (GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH > param_type))
    {
        if ((data == NULL) || (data_size < 1))
        {
             EPGE_DBG(("GSUTIL_GetParameterFromParambag: invalid parameter passed"));
             return status;
        }
        param_bag_param.data.aggr_data.pData = data;
        param_bag_param.data.aggr_data.data_len = data_size;
    }

    gsa_status = GSA_PARAMMGR_API_ParameterBagGetParameter(param_bag, &param_bag_param, 1);

    if ((gsa_status == GSA_API_STATUS_OK) && (param_bag_param.validity == GSA_PARAMETER_VALID))
    {
        if ((GSA_PARAM_TYPE_STRING_INVLAID_LOW < param_type) &&
            (GSA_PARAM_TYPE_STRING_INVLAID_HIGH > param_type))
        {
            if (param_bag_param.data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
            {
                memcpy(data, &(param_bag_param.data.string_data.string.system_string), sizeof(SYSTEMSTRING_Handle));
                EPGE_DBG(("GSUTIL_GetParameterFromParambag: system_string handle:[0x%x]", param_bag_param.data.string_data.string.system_string));
            }
            else if (param_bag_param.data.string_data.string_type == GSA_STRING_TYPE_PLAIN_STRING)
            {
                /*pointer assignment*/
                ((GSA_PLAIN_STRING*)data)->pString = param_bag_param.data.string_data.string.plain_string.pString;
                ((GSA_PLAIN_STRING*)data)->string_len = param_bag_param.data.string_data.string.plain_string.string_len;
            }
            else
            {
                EPGE_DBG(("GSUTIL_GetParameterFromParambag: Undefined string type [%d]",param_bag_param.data.string_data.string_type));
            }
        }
        else if ((GSA_PARAM_TYPE_INTEGER_INVALID_LOW < param_type) &&
            (GSA_PARAM_TYPE_INTEGER_INVALID_HIGH > param_type))
        {
            memcpy(data, &(param_bag_param.data.int_value), sizeof(ULONG));
            EPGE_DBG(("GSUTIL_GetParameterFromParambag: Integer val:[%d]", param_bag_param.data.int_value));
        }
        else if ((GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW < param_type) &&
            (GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH > param_type))
        {
            /* Do nothing as o/p is already copied to the aggr_data which caller can retrieve */
        }
        else
        {
            EPGE_DBG(("GSUTIL_GetParameterFromParambag: param_type [%d] not supported", param_type));
        }
    }

    status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);

    EPGE_DBG(("GSUTIL_GetParameterFromParambag: validity:[%d] param_bag:[%d]", param_bag_param.validity, param_bag));
    EPGE_DBG(("GSUTIL_GetParameterFromParambag: status:[%d]", status));

    return status;
}

GS_STATUS GSUTIL_GetCByteArrayFromSysLocator(
    _in_ GSA_LOCATOR *loc, _in_ ULONG max_len, _in_ ULONG prop_id, _out_ UBYTE *buf)
{
    STATUS status = ERROR;
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle handle = SYSTEMLOCATOR_NULL_HANDLE;

    if (loc->type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
    {
        handle = loc->locator.locator_handle;
        EPGE_DBG(("GSUTIL_GetCByteArrayFromSysLocator handle:[0x%x]", handle));

        if ((handle != SYSTEMLOCATOR_NULL_HANDLE) && (handle != SYSTEMLOCATOR_ILLEGAL_HANDLE))
        {
            status = ENGAPICmcUtilGetCByteArrayFromSysLocator(handle,
                prop_id, max_len, buf);

            if (status == OK)
            {
                gs_status = GS_STATUS_OK;
                EPGE_DBG(("GSUTIL_GetCByteArrayFromSysLocator buf:[%s]", buf));
            }
        }
    }

    EPGE_DBG(("GSUTIL_GetCByteArrayFromSysLocator status:[%d]", gs_status));

    return gs_status;
}

SYSTEMUTIL_DLIST_ListNode_t GSUTIL_GetNextListNode(_in_ SYSTEMUTIL_DLIST_List_t list,
    _in_ SYSTEMUTIL_DLIST_ListNode_t ref_node)
{
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    if (list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        return temp_node;
    }

    if (ref_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /* Get the first node*/
        temp_node = SYSTEMUTIL_DLIST_First(list);
    }
    else
    {
        temp_node = SYSTEMUTIL_DLIST_Next(list, ref_node);
    }

    return temp_node;
}

GSA_API_STATUS GSUTIL_SetLanguageSearchParameters(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ GSA_SEARCH_SOURCE source_mask, _in_ GSA_PARAM_TYPE param_type,
    _in_ SYSTEMLANG_ISO639 *language, UBYTE * lang)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;

    sys_status = SYSTEMLANG_MapIso639(lang, language);
    if (sys_status == SYSTEMLANG_STATUS_OK)
    {
        gsa_status = GSUTIL_FillParameterBag(param_bag, param_type,
            SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
            language, sizeof(SYSTEMLANG_ISO639));
        EPGE_DBG(("GSUTIL_SetLanguageSearchParameters: language: [%s] status = [%d]",
            lang,gsa_status));
    }
    return gsa_status;
}

GS_STATUS GSUTIL_GetClientId(_in_ UBYTE * lang,
    _out_ SYSTEMSTRING_Handle * client_string_handle)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    STATUS status = ERROR;
    UBYTE client_id_str[CLIENT_ID_LENGTH] = {0};

    /* status returned from this function will be always OK */
    status = APPBASE_GetClientId(client_id_str);
    if (status == OK)
    {
        gs_status = ENGAPICmcUtilCreateSystemString(client_id_str, lang,
            strlen((char *)client_id_str), client_string_handle);
        EPGE_DBG(("GSUTIL_GetClientId: CLIENT ID: [%s] strlength [%d] status = [%d]",
            client_id_str, strlen((char *)client_id_str), gs_status));
    }
    else
    {
        EPGE_DBG(("GSUTIL_GetClientId: VIDEOGUARD_GetSmartCardID status = [%d]",
            gs_status));
    }

    return gs_status;
}

GS_STATUS GSUTIL_ConvertGsaToEngineStatus(_in_ GSA_API_STATUS gsa_status)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    switch(gsa_status)
    {
    case GSA_API_STATUS_OK:
    case GSA_API_STATUS_ASYNC:
        status = GS_STATUS_OK;
        break;

    case GSA_API_STATUS_INVALID_PARAM:
        status = GS_STATUS_INVALID_PARAM;
        break;

    case GSA_API_STATUS_OUT_OF_MEMORY:
        status = GS_STATUS_OUT_OF_MEMORY;
        break;

    case GSA_API_STATUS_OUT_OF_RESOURCE:
        status = GS_STATUS_OUT_OF_RESOURCE;
        break;

    case GSA_API_STATUS_ILLEGAL_OPERATION:
        status = GS_STATUS_ILLEGAL_OPERATION;
        break;

    case GSA_API_STATUS_NOT_SUPPORTED:
        status = GS_STATUS_NOT_SUPPORTED;
        break;

    case GSA_API_STATUS_NOT_OK:
    case GSA_API_STATUS_FAILED:
    default:
        status = GS_STATUS_NOT_OK;
        break;
    }

    return status;
}

GS_STATUS GSUTIL_GetEngineResultTypeFromGSAResultElem(_in_ GSA_RESULT_ELEM *gsa_result,
    _in_out_ CONTENT_SOURCE_TYPE *result_source_type)
{
    GS_STATUS status = GS_STATUS_OK;
    GSA_RESULT_ELEMENT_DVR_EVENT *dvr_event = NULL;

    switch (gsa_result->type)
    {
    case GSA_RESULT_ELEM_TYPE_SI_EVENT:
        *result_source_type = CONTENT_SOURCE_TYPE_BROADCAST_EVENT;
        break;

    case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
        /* Check whether it is a recorded content or the PDL downloaded content. */
        dvr_event = &gsa_result->elem.dvr_info;

        if (dvr_event->dvr_flag & GSA_RESULT_ATTRIB_PDL)
        {
            /* Its a PDL downloaded content. */
            *result_source_type = CONTENT_SOURCE_TYPE_DOWNLOADED_EVENT;
        }
        else
        {
            *result_source_type = CONTENT_SOURCE_TYPE_RECORDED_EVENT;
        }
        break;

    case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
        *result_source_type = CONTENT_SOURCE_TYPE_VOD_ASSET;
        break;

    case GSA_RESULT_ELEM_TYPE_PDL_ASSET:
        *result_source_type = CONTENT_SOURCE_TYPE_PDL_ASSET;
        break;

    case GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET:
        *result_source_type = CONTENT_SOURCE_TYPE_CATCHUP_TV_ASSET;
        break;

    case GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET:
        *result_source_type = CONTENT_SOURCE_TYPE_RESTART_TV_ASSET;
        break;

    case GSA_RESULT_ELEM_TYPE_GROUP_CONTENT:
        *result_source_type = CONTENT_SOURCE_TYPE_GROUP_ASSET;
        break;

    case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
        *result_source_type = CONTENT_SOURCE_TYPE_DLNA_ASSET;
        break;

#ifdef FEATURE_GSA_PURCHASE_HISTORY
    case GSA_RESULT_ELEM_TYPE_PURCHASE_HISTORY:
        *result_source_type = CONTENT_SOURCE_TYPE_PURCHASE_HISTORY;
        break;
#endif

    default:
        EPGE_ERROR_DBG(("GSUTIL_GetEngineResultTypeFromGSAResultElem: Unknown GSA result type [%d] passed",
            gsa_result->type));
        status = GS_STATUS_NOT_OK;
        break;
    }

    EPGE_DBG(("GSUTIL_GetEngineResultTypeFromGSAResultElem: gsa_result_type: [%d] result_source_type: [%d]",
        gsa_result->type, *result_source_type));

    return status;
}

#ifdef FEATURE_MEDIA_EXTENDER
/* Converts the GSA result item type to DLNA item type */
NAV_OBJECT_TYPE GSUTIL_ConvertGSAItemTypeToDlnaItemType(
    _in_ GSA_RESULT_DLNA_ASSET_TYPE result_type)
{
    NAV_OBJECT_TYPE dlna_item_type = CDS_DUMMY;

    EPGE_DBG(("ConvertResultItemtypeToDlnaItemType: GSA result_type [%ld]", result_type));

    switch(result_type)
    {
        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO:
        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT:
            dlna_item_type = CDS_AUDIO_ITEM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE:
        case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT:
            dlna_item_type = CDS_IMAGE_ITEM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO:
        case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT:
            dlna_item_type = CDS_VIDEO_ITEM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK:
            dlna_item_type = CDS_MUSIC_TRACK;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST:
            dlna_item_type = CDS_AUDIO_BROADCAST;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK:
            dlna_item_type = CDS_AUDIO_BOOK;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE:
            dlna_item_type = CDS_MOVIE;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST:
            dlna_item_type = CDS_VIDEO_BROADCAST;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP:
            dlna_item_type = CDS_MUSIC_VIDEOCLIP;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_ITEM:
            dlna_item_type = CDS_PLAYLIST_ITEM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_TEXT_ITEM:
            dlna_item_type = CDS_TEXT_ITEM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_CONTAINER:
            dlna_item_type = CDS_CONTAINER;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO:
            dlna_item_type = CDS_PHOTO;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST:
            dlna_item_type = CDS_MUSIC_ARTIST;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER:
            dlna_item_type = CDS_PLAYLIST_CONTAINER;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_ALBUM:
            dlna_item_type = CDS_ALBUM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM:
            dlna_item_type = CDS_MUSIC_ALBUM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM:
            dlna_item_type = CDS_PHOTO_ALBUM;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER:
            dlna_item_type = CDS_STORAGE_FOLDER;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_GENRE:
            dlna_item_type = CDS_MUSIC_GENRE;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_PERSON:
            dlna_item_type = CDS_PERSON;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE:
            dlna_item_type = CDS_MUSIC_GENRE;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE:
            dlna_item_type = CDS_MOVIE_GENRE;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_GENRE:
            dlna_item_type = CDS_GENRE;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME:
            dlna_item_type = CDS_STORAGE_VOLUME;
        break;

        case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM:
            dlna_item_type = CDS_STORAGE_SYSTEM;
        break;

        /* All the below will come under default only
        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM: Fusion specific TYPE
        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ARTIST: Fusion specific TYPE
        case GSA_RESULT_DLNA_ASSET_TYPE_UNDEF:
        case GSA_RESULT_DLNA_ASSET_TYPE_LAST_VALUE:*/
        default:
            dlna_item_type = CDS_DUMMY;
        EPGE_DBG(("ConvertResultItemtypeToDlnaItemType: ERROR NOT VALID TYPE"));
        break;
    }

    EPGE_DBG(("ConvertResultItemtypeToDlnaItemType: dlna_item_type [%ld]", dlna_item_type));

    return dlna_item_type;
}
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

GSA_SEARCH_TARGET_MASK GSUTIL_GetGSATargetMaskFromOriginArray(_in_ CONTENT_ORIGIN_FILTER *origin_filter)
{
    ULONG count = 0;
    GSA_SEARCH_TARGET_MASK gsa_target_mask = GSA_SEARCH_TARGET_INVALID;

    if (origin_filter->num_of_origins > 0)
    {
        for (count = 0; count < origin_filter->num_of_origins; count++)
        {
            switch (origin_filter->origin[count])
            {
                case ORIGIN_TYPE_HOME_NETWORK:
                    EPGE_DBG(("GSUTIL_GetGSATargetMaskFromOriginArray: ORIGIN_TYPE_HOME_NETWORK"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_HOME_NETWORK;
                    break;
                case ORIGIN_TYPE_REMOTE_NETWORK:
                    EPGE_DBG(("GSUTIL_GetGSATargetMaskFromOriginArray: ORIGIN_TYPE_REMOTE_NETWORK"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_REMOTE_SERVER;
                    break;
                case ORIGIN_TYPE_LOCAL:
                    EPGE_DBG(("GSUTIL_GetGSATargetMaskFromOriginArray: ORIGIN_TYPE_LOCAL"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_LOCAL;
                    break;
                default:
                    EPGE_DBG(("GSUTIL_GetGSATargetMaskFromOriginArray: default. Setting GSA_SEARCH_TARGET_ALL"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_ALL;
                    break;
            }
        }
    }
    else
    {
        EPGE_DBG(("GSUTIL_GetGSATargetMaskFromOriginArray: No origin information provided by application."
            " Setting ALL by default."));
        gsa_target_mask = GSA_SEARCH_TARGET_ALL;
    }

    EPGE_DBG(("GSUTIL_GetGSATargetMaskFromOriginArray: target_mask: [%x]", gsa_target_mask));
    return gsa_target_mask;
}

GSA_API_STATUS GSUTIL_SetOriginFilterList(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ CONTENT_ORIGIN_FILTER_LIST *origin_filter_list, _out_ GSA_SEARCH_SOURCE *source_mask,
    _in_out_ GSA_SEARCH_SOURCE_TARGET_LIST *source_target_list)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GSA_SEARCH_SOURCE_TARGET *source_elem = NULL;
    USHORT count = 0;

    /* Allocate memory for the provided number of source elements. */
    source_target_list->search_source_target_list =
        (GSA_SEARCH_SOURCE_TARGET*)
            APIMalloc(sizeof(GSA_SEARCH_SOURCE_TARGET) * origin_filter_list->num_of_items);

    if (source_target_list->search_source_target_list != NULL)
    {
        memset(source_target_list->search_source_target_list,
                0, (source_target_list->nb_values * sizeof(GSA_SEARCH_SOURCE_TARGET)));

        /* Update the count in out param. */
        source_target_list->nb_values = origin_filter_list->num_of_items;

        /* Fill the list in a loop. */
        source_elem = source_target_list->search_source_target_list;

        for (count = 0; count < origin_filter_list->num_of_items; count++)
        {
            source_elem[count].source =
                GSUTIL_GetGSASourceMaskFromEngineSourceMask(origin_filter_list->origin_filter[count].source);
            *source_mask |= source_elem[count].source;

            source_elem[count].targets =
                GSUTIL_GetGSATargetMaskFromOriginArray(&origin_filter_list->origin_filter[count]);

            EPGE_DBG(("GSUTIL_SetOriginFilterList: source_elem: source: [%x] targets = [%x]",
                source_elem[count].source, source_elem[count].targets));
        }

        gsa_status = GSA_API_STATUS_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("GSUTIL_SetOriginFilterList: APIMalloc failed!!!!"));
    }

    if (GSA_API_STATUS_OK == gsa_status)
    {
        gsa_status = GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST,
            SEARCH_PARAM_DATA_TYPE_AGGREGATE, *source_mask, GSA_PARAMETER_VALID,
            source_target_list, sizeof(GSA_SEARCH_SOURCE_TARGET_LIST));

        EPGE_DBG(("GSUTIL_SetOriginFilterList: GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST: status = [%x]",
            gsa_status));
    }

    EPGE_DBG(("GSUTIL_SetOriginFilterList: source_mask: [%x] return gsa_status = [%x]",
        *source_mask, gsa_status));
    return gsa_status;
}

ULONG GSUTIL_GetEngineSearchFieldFromGSASearchField(_in_ ULONG gsa_search_field,
                                                    _in_ ULONG app_search_field)
{
    ULONG search_field = 0;

    switch (gsa_search_field)
    {
        case GSA_SEARCH_STRING_FIELD_SYNOPSIS:
            search_field = SEARCH_FIELD_DESCRIPTION;
            break;

        case GSA_SEARCH_STRING_FIELD_RESULT_NAME:
            if (app_search_field & SEARCH_FIELD_PERSON_FAMILY_NAME) {
                search_field |= SEARCH_FIELD_PERSON_FAMILY_NAME;
            }

            if (app_search_field & SEARCH_FIELD_PERSON_GIVEN_NAME){
                search_field |= SEARCH_FIELD_PERSON_GIVEN_NAME;
            }

            if (app_search_field & SEARCH_FIELD_PERSON_TITLE){
                search_field |= SEARCH_FIELD_PERSON_TITLE;
            }

            if (app_search_field & SEARCH_FIELD_TITLE){
                search_field |= SEARCH_FIELD_TITLE;
            }
            break;

        case GSA_SEARCH_STRING_FIELD_CREDIT:
            if (app_search_field & SEARCH_FIELD_CHARACTER_CREDIT){
                search_field |= SEARCH_FIELD_CHARACTER_CREDIT;
            }

            if (app_search_field & SEARCH_FIELD_ORGANISATION_CREDIT){
                search_field |= SEARCH_FIELD_ORGANISATION_CREDIT;
            }
            break;

        case GSA_SEARCH_STRING_FIELD_KEYWORD:
                search_field |= SEARCH_FIELD_KEYWORDS;
            break;

        default:
            EPGE_DBG(("GSUTIL_GetEngineSearchFieldFromGSASearchField: [0x%x]",
                search_field, gsa_search_field));
            break;
    }

    EPGE_DBG(("GSUTIL_GetEngineSearchFieldFromGSASearchField Engine SearchField [0x%x] GSA SearchField: [0x%x]",
        search_field, gsa_search_field));

    return search_field;
}

static void MapEventStatus(_in_ ULONG *event_status_mask,
    _out_ GSA_DVR_BOOKING_INFO **booking_info_elem)
{
    EPGE_DBG(("MapEventStatus: [Entry] event_status_mask[%p], booking_info_elem [%p]",
                event_status_mask, *booking_info_elem));
    do
    {
        /* Extract from event status mask */
        if ((*event_status_mask & EVENT_STATUS_BOOKED_FOR_RECORDING_MASK) == EVENT_STATUS_BOOKED_FOR_RECORDING_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_BOOKED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STARTING_RECORDING_MASK) == EVENT_STATUS_STARTING_RECORDING_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_STARTING;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STARTING_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_RECORDING_IN_PROGRESS_MASK) == EVENT_STATUS_RECORDING_IN_PROGRESS_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_IN_PROGRESS;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_ALL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_RECORDING_IN_PROGRESS_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STOPPING_RECORDING_MASK) == EVENT_STATUS_STOPPING_RECORDING_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_STOPPING;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STOPPING_RECORDING_MASK);
            break;
        }

        if((*event_status_mask & EVENT_STATUS_RECORDED_MASK) == EVENT_STATUS_RECORDED_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_COMPLETED;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_ALL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_RECORDED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_SUSPENDED_RECORDING_MASK) == EVENT_STATUS_SUSPENDED_RECORDING_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_SUSPENDED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_SUSPENDED_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_FAILED_RECORDING_MASK) == EVENT_STATUS_FAILED_RECORDING_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_FAILED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_FAILED_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_RECORDED_MASK) == EVENT_STATUS_PARTIAL_RECORDED_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_COMPLETED;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_RECORDED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_RECORDING_MASK) == EVENT_STATUS_PARTIAL_RECORDING_MASK)
        {
            (*booking_info_elem)->status.record_status = GSA_DVR_RECORD_STATUS_IN_PROGRESS;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK) == EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_BOOKED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STARTING_DOWNLOAD_MASK) == EVENT_STATUS_STARTING_DOWNLOAD_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_STARTING;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STARTING_DOWNLOAD_MASK);
            break;
        }

        if((*event_status_mask & EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK) == EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STOPPING_DOWNLOAD_MASK) == EVENT_STATUS_STOPPING_DOWNLOAD_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_STOPPING;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STOPPING_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_DOWNLOADED_MASK) == EVENT_STATUS_DOWNLOADED_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_COMPLETED;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_ALL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_DOWNLOADED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK) == EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_SUSPENDED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_FAILED_DOWNLOAD_MASK) == EVENT_STATUS_FAILED_DOWNLOAD_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_FAILED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_FAILED_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_DOWNLOADED_MASK) == EVENT_STATUS_PARTIAL_DOWNLOADED_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_COMPLETED;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_DOWNLOADED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_DOWNLOADING_MASK) == EVENT_STATUS_PARTIAL_DOWNLOADING_MASK)
        {
            (*booking_info_elem)->status.download_status = GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS;
            (*booking_info_elem)->content_status = GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_DOWNLOADING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_BOOKED_FOR_REMINDER_MASK) == EVENT_STATUS_BOOKED_FOR_REMINDER_MASK)
        {
            (*booking_info_elem)->status.reminder_status= GSA_DVR_REMINDER_STATUS_BOOKED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_BOOKED_FOR_REMINDER_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_REMINDED_MASK) == EVENT_STATUS_REMINDED_MASK)
        {
            (*booking_info_elem)->status.reminder_status = GSA_DVR_REMINDER_STATUS_COMPLETED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_REMINDED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_FAILED_REMINDER_MASK) == EVENT_STATUS_FAILED_REMINDER_MASK)
        {
            (*booking_info_elem)->status.reminder_status = GSA_DVR_REMINDER_STATUS_FAILED;
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_FAILED_REMINDER_MASK);
            break;
        }
    } while (0);

    EPGE_DBG(("MapEventStatus: [Exit] event_status_mask[%lu], booking_info_elem [%p]",
            *event_status_mask, *booking_info_elem));
}

static void MapClassificationType(_in_ ULONG filter_classifcation_type,
    _out_ GSA_CONTENT_CLASSIFICATION_TYPE *classification_type_list)
{
    EPGE_DBG(("MapClassificationType: Input filter_classifcation_type [%lu]",
                filter_classifcation_type));

    if ((filter_classifcation_type & CLASSIFICATION_TYPE_REGULAR_MASK) == CLASSIFICATION_TYPE_REGULAR_MASK)
    {
       *classification_type_list = GSA_CONTENT_CLASSIFICATION_TYPE_REGULAR;
       classification_type_list++;
    }

    if ((filter_classifcation_type & CLASSIFICATION_TYPE_TRAILER_MASK) == CLASSIFICATION_TYPE_TRAILER_MASK)
    {
       *classification_type_list = GSA_CONTENT_CLASSIFICATION_TYPE_TRAILER;
       classification_type_list++;
    }

    if ((filter_classifcation_type & CLASSIFICATION_TYPE_MARKETING_VIDEO_MASK)
            ==  CLASSIFICATION_TYPE_MARKETING_VIDEO_MASK)
    {
       *classification_type_list = GSA_CONTENT_CLASSIFICATION_TYPE_MARKETING_VIDEO;
       classification_type_list++;
    }

    if ((filter_classifcation_type & CLASSIFICATION_TYPE_HELP_VIDEO_MASK)
        == CLASSIFICATION_TYPE_HELP_VIDEO_MASK)
    {
       *classification_type_list = GSA_CONTENT_CLASSIFICATION_TYPE_HELP_VIDEO;
       classification_type_list++;
    }
}

static GSA_SEARCH_TARGET_MASK GetGSATargetMaskFromDVRBookingInfo(
                                                    _in_ DVR_FILTER *dvr_filter)
{
    ULONG count = 0;
    GSA_SEARCH_TARGET_MASK gsa_target_mask = GSA_SEARCH_TARGET_INVALID;

    if (dvr_filter->num_of_origins > 0)
    {
        for (count = 0; count < dvr_filter->num_of_origins; count++)
        {
            switch (dvr_filter->origin[count])
            {
                case ORIGIN_TYPE_HOME_NETWORK:
                    EPGE_DBG(("GetGSATargetMaskFromDVRBookingInfo: ORIGIN_TYPE_HOME_NETWORK"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_HOME_NETWORK;
                    break;
                case ORIGIN_TYPE_REMOTE_NETWORK:
                    EPGE_DBG(("GetGSATargetMaskFromDVRBookingInfo: ORIGIN_TYPE_REMOTE_NETWORK"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_REMOTE_SERVER;
                    break;
                case ORIGIN_TYPE_LOCAL:
                    EPGE_DBG(("GetGSATargetMaskFromDVRBookingInfo: ORIGIN_TYPE_LOCAL"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_LOCAL;
                    break;
                default:
                    EPGE_DBG(("GetGSATargetMaskFromDVRBookingInfo: default. Setting GSA_SEARCH_TARGET_ALL"));
                    gsa_target_mask |= GSA_SEARCH_TARGET_ALL;
                    break;
            }
        }
    }
    else
    {
        EPGE_DBG(("GetGSATargetMaskFromDVRBookingInfo: No origin information provided by application."
            " Setting ALL by default."));
        gsa_target_mask = GSA_SEARCH_TARGET_ALL;
    }

    EPGE_DBG(("GetGSATargetMaskFromDVRBookingInfo: target_mask: [%x]", gsa_target_mask));
    return gsa_target_mask;
}

static GS_STATUS MapGSABookingInfoFromDVRFilter(_in_ DVR_FILTER * dvr_filter,
    _out_ GSA_DVR_BOOKING_INFO **booking_info_elem)
{
    GS_STATUS gs_status = GS_STATUS_OK;
    SHORT num_of_masks = 0;

    EPGE_DBG(("MapGSABookingInfoFromDVRFilter: [Entry] dvr_filter[%p], booking_info_elem [%p]," \
        "num_of_masks [%d]", dvr_filter, *booking_info_elem, dvr_filter->nb_event_status_masks));

    num_of_masks = dvr_filter->nb_event_status_masks;

    do
    {
        switch (dvr_filter->booking_type)
        {
            case CONTENT_BOOKING_TYPE_EXPLICIT:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_RECORDING;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_EVENT_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_USER;
                break;

            case CONTENT_BOOKING_TYPE_SINGLE_TBR:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_RECORDING;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_TIME_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_USER;
                break;

            case CONTENT_BOOKING_TYPE_RECURRING_TBR:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_RECORDING;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_TIME_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_TIME_BASE_SIGNUP;
                break;

            case CONTENT_BOOKING_TYPE_PUSH:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_RECORDING;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_EVENT_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP;
                break;

            case CONTENT_BOOKING_TYPE_DOWNLOAD:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_CONTENT_DOWNLOAD;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_USER;
                break;

            case CONTENT_BOOKING_TYPE_REMOTE_RECORD:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_RECORDING;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_EVENT_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_REMOTE;
                break;

            case CONTENT_BOOKING_TYPE_REMOTE_REMINDER:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_REMINDER;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_EVENT_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_REMOTE;
                break;

            case CONTENT_BOOKING_TYPE_REMOTE_DOWNLOAD:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_CONTENT_DOWNLOAD;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_REMOTE;
                break;

            case CONTENT_BOOKING_TYPE_SERIES_LINKED:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_RECORDING;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_EVENT_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP;
                break;

            case CONTENT_BOOKING_TYPE_REMINDER:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_REMINDER;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_EVENT_BASE;
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_USER;
                break;

            case CONTENT_BOOKING_TYPE_PRIME:
                (*booking_info_elem)->booking_type = GSA_DVR_BOOKING_TYPE_PRIME;
                (*booking_info_elem)->booking_mode = GSA_DVR_BOOKING_MODE_EVENT_BASE;

                /* booking_source is not considered because all prime time event should return */
                (*booking_info_elem)->booking_source = GSA_DVR_BOOKING_SOURCE_UNDEF;
                break;

            default:
                gs_status = GS_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("MapGSABookingInfoFromDVRFilter: Unsupported booking type!"));
                break;
        }

        if ((GS_STATUS_OK == gs_status) && (dvr_filter->nb_event_status_masks))
        {
            (*booking_info_elem)->playback_status = dvr_filter->playable_state;
            EPGE_DBG(("MapGSABookingInfoFromDVRFilter: Playable_state[%d]",
                dvr_filter->playable_state));
            MapEventStatus(&(dvr_filter->event_status_mask), booking_info_elem);
        }

        if (GS_STATUS_OK == gs_status)
        {
            (*booking_info_elem)->search_target = GetGSATargetMaskFromDVRBookingInfo(dvr_filter);
            EPGE_DBG(("MapGSABookingInfoFromDVRFilter: search_target[%d]",
                        (*booking_info_elem)->search_target));
        }

        (*booking_info_elem)++;
        num_of_masks--;
    } while (num_of_masks > 0);

    EPGE_DBG(("MapGSABookingInfoFromDVRFilter: [Exit] dvr_filter[%p], booking_info_elem [%p], num_of_masks [%d]",
                dvr_filter, *booking_info_elem, num_of_masks));
    return gs_status;
}

static GS_STATUS SetDVRBookingInfoList(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ DVR_FILTER_LIST *dvr_filter_list, _in_ GSA_SEARCH_SOURCE source_mask,
    _in_ GSA_DVR_BOOKING_INFO_LIST *booking_info_list)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GSA_DVR_BOOKING_INFO *booking_info_elem = NULL;
    USHORT count = 0;

    memset(booking_info_list->booking_info_list, 0, (booking_info_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)));
    booking_info_elem = booking_info_list->booking_info_list;

    for (count = 0; count < dvr_filter_list->num_of_filters; count++)
    {
        gs_status = MapGSABookingInfoFromDVRFilter(&(dvr_filter_list->dvr_filters[count]),
            &booking_info_elem);

        if (GS_STATUS_OK != gs_status)
        {
            break;
        }
    }

#ifdef GLOBAL_SEARCH_DEBUG
    PrintDVRFilterDebug(booking_info_list);
#endif

    if (GS_STATUS_OK == gs_status)
    {
        gsa_status = GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST,
            SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
            booking_info_list, sizeof(GSA_DVR_BOOKING_INFO_LIST));

        EPGE_DBG(("SetDVRBookingInfoList: GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST: status = [%d]",
            gsa_status));
        gs_status = (gsa_status == GSA_API_STATUS_OK) ? GS_STATUS_OK : GS_STATUS_NOT_OK;
    }

    return gs_status;
}

static GS_STATUS SetClassificationTypeSearchParameter(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ DVR_FILTER_LIST *dvr_filter_list, _in_ GSA_SEARCH_SOURCE source_mask,
    _in_ GSA_CONTENT_CLASSIFICATION_TYPE_LIST *content_classification_list)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    USHORT count = 0;
    GSA_CONTENT_CLASSIFICATION_TYPE *classification_type = NULL;
#ifdef GLOBAL_SEARCH_DEBUG
    USHORT num_of_masks = 0;
#endif

    classification_type = content_classification_list->content_classfication_list;

    for (count = 0; count < dvr_filter_list->num_of_filters; count++)
    {
        EPGE_DBG(("SetClassificationTypeSearchParameter: dvr_filter_list->dvr_filters[%d].classification_type = [%lu]",
                count, dvr_filter_list->dvr_filters[count].classification_type_mask));

        /* Only one of the filters can be of type DOWNLOAD.. Process that & then break out of the loop. */
        if (dvr_filter_list->dvr_filters[count].booking_type == CONTENT_BOOKING_TYPE_DOWNLOAD)
        {
            MapClassificationType(dvr_filter_list->dvr_filters[count].classification_type_mask,
                classification_type);

#ifdef GLOBAL_SEARCH_DEBUG
            EPGE_DBG(("SetClassificationTypeSearchParameter: Classification List is:"));
            for(num_of_masks = 0; num_of_masks < content_classification_list->nb_values; num_of_masks++)
            {
                EPGE_DBG(("content_classification_list.content_classfication_list[%d] = %d", num_of_masks,
                    content_classification_list->content_classfication_list[num_of_masks]));
            }
#endif
            gsa_status = GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST,
                        SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
                        content_classification_list,
                        sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST));
            break;
        }
    }
    return ((gsa_status == GSA_API_STATUS_OK)? GS_STATUS_OK: GS_STATUS_NOT_OK);
}

static void GetNumberOfClassificationTypes(_in_ DVR_FILTER_LIST* dvr_filter_list,
    _out_ ULONG *num_of_values)
{
    USHORT count = 0;
    ULONG filter_mask = 0;

    EPGE_DBG(("GetNumberOfClassificationTypes: dvr_filter_list->num_of_filters[%d]",
            dvr_filter_list->num_of_filters));

    for (count = 0; count < dvr_filter_list->num_of_filters; count++)
    {
        if (dvr_filter_list->dvr_filters[count].booking_type == CONTENT_BOOKING_TYPE_DOWNLOAD)
        {
            filter_mask = dvr_filter_list->dvr_filters[count].classification_type_mask;
            COUNT_BITS_SET(filter_mask, *num_of_values);
            break;
        }
    }
    EPGE_DBG(("GetNumberOfClassificationTypes: Returning num_of_values [%lu]", *num_of_values));
}

static GS_STATUS SetContentClassificationListParam(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ DVR_FILTER_LIST *dvr_filter_list, _in_ GSA_SEARCH_SOURCE source_mask,
    _in_out_ GSA_CONTENT_CLASSIFICATION_TYPE_LIST *content_classification)
{
    GS_STATUS status = GS_STATUS_OK;

    GetNumberOfClassificationTypes(dvr_filter_list,
                                    (ULONG*)(&content_classification->nb_values));
    EPGE_DBG(("SetContentClassificationListParam: content_classification.nb_values = %d",
        content_classification->nb_values));

    if (content_classification->nb_values > 0)
    {
        content_classification->content_classfication_list =
            (GSA_CONTENT_CLASSIFICATION_TYPE*)
                APIMalloc(content_classification->nb_values * sizeof(GSA_CONTENT_CLASSIFICATION_TYPE));

        if (NULL != content_classification->content_classfication_list)
        {
            status = SetClassificationTypeSearchParameter(param_bag, dvr_filter_list,
                source_mask, content_classification);
        }
        else
        {
            EPGE_ERROR_DBG(("SetContentClassificationListParam: APIMalloc() failed."
                " content_classification->nb_values: [%d]",
                content_classification->nb_values));
            status = GS_STATUS_NOT_OK;
        }
    }
    else
    {
        EPGE_DBG(("SetContentClassificationListParam: No Classification type set in DVRFilter"));
    }
    return status;
}

/* This function returns the number of structures that need to be malloc'd before setting
 * GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST. If only booking type is set (without any event
 * status mask), the total count should be incremented by one. If not, the count should
 * be incremented by the number of event masks set.
 */
static void GetNumberOfGSABookingInfo(_in_ DVR_FILTER_LIST* dvr_filter_list,
    _out_ ULONG *num_of_values)
{
    USHORT num_of_masks = 0;
    USHORT count = 0;

    EPGE_DBG(("GetNumberOfGSABookingInfo: dvr_filter_list->num_of_filters[%d]",
            dvr_filter_list->num_of_filters));

    /* Find the number of event status masks set in all the filters. */
    for (count = 0; count < dvr_filter_list->num_of_filters; count++)
    {
        num_of_masks = dvr_filter_list->dvr_filters[count].nb_event_status_masks;

        /* If only booking type is specified & event staus is not specified, increment total value by 1. */
        if (num_of_masks == 0)
        {
            *num_of_values += 1;
        }
        else
        {
            *num_of_values += num_of_masks;
        }
    }

    EPGE_DBG(("GetNumberOfGSABookingInfo: Returning num_of_values [%lu]", *num_of_values));
}

GS_STATUS GSUTIL_SetDVRFilterArrayParam(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ DVR_FILTER_LIST *dvr_filter_list, _in_ GSA_SEARCH_SOURCE source_mask,
    _in_out_ GSA_DVR_BOOKING_INFO_LIST *booking_info,
    _in_out_ GSA_CONTENT_CLASSIFICATION_TYPE_LIST *content_classification)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    GetNumberOfGSABookingInfo(dvr_filter_list, (ULONG*)(&booking_info->nb_values));
    EPGE_DBG(("GSUTIL_SetDVRFilterArrayParam: booking_info.nb_values = %d",
        booking_info->nb_values));

    booking_info->booking_info_list =
        (GSA_DVR_BOOKING_INFO*)APIMalloc(booking_info->nb_values *
            sizeof(GSA_DVR_BOOKING_INFO));

    if (NULL != booking_info->booking_info_list)
    {
        status = SetDVRBookingInfoList(param_bag, dvr_filter_list, source_mask, booking_info);

        if (GS_STATUS_OK == status)
        {
            status = SetContentClassificationListParam(param_bag, dvr_filter_list, source_mask,
                content_classification);
            if (GS_STATUS_OK != status)
            {
                EPGE_ERROR_DBG(("GSUTIL_SetDVRFilterArrayParam: SetContentClassificationListParam() failed."));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("GSUTIL_SetDVRFilterArrayParam: SetDVRBookingInfoList() failed."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GSUTIL_SetDVRFilterArrayParam: APIMalloc() failed. booking_info->nb_values: [%d]",
            booking_info->nb_values));
    }

    return status;
}

#ifdef GLOBAL_SEARCH_DEBUG
static void PrintDVRFilterDebug(GSA_DVR_BOOKING_INFO_LIST *booking_info_list)
{
    USHORT count = 0;

    EPGE_DBG(("****************Before setting to GSA*****************"));
    for (count = 0; count < booking_info_list->nb_values; count++)
    {
        EPGE_DBG(("Booking Type = %d\nBooking Mode = %d\nBooking Source = %d\nContent Status = %d\n"\
            "Event Status = %d\n",
            booking_info_list->booking_info_list[count].booking_type,
            booking_info_list->booking_info_list[count].booking_mode,
            booking_info_list->booking_info_list[count].booking_source,
            booking_info_list->booking_info_list[count].content_status,
            booking_info_list->booking_info_list[count].status));
    }
}
#endif /* GLOBAL_SEARCH_DEBUG */
#endif /* FEATURE_GLOBAL_SEARCH */

