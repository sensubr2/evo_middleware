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
*  File Name           :  gsresultmap.c                                       *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to map GSA results type to GS(engine)     *
*                         result type                                         *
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
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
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
#include "gsresultmap.h"
#include "gsutil.h"
#include "applog.h"
#include "cmc_util.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/****************************Static Functions Declaration *********************/
static void CopyBroadcastSearchResultElement(_in_ GSA_RESULT_ELEMENT_SI_EVENT *result_elem,
    _out_ BROADCAST_RESULT_ELEM *result);

static void CopyRecordedSearchResultElement(_in_ GSA_RESULT_ELEMENT_DVR_EVENT *result_elem,
    _out_ RECORDED_RESULT_ELEM *result);

static void CopyOnDemandSearchResultElement(_in_ GSA_RESULT_ELEMENT_ON_DEMAND_ASSET *result_elem,
    _out_ ON_DEMAND_RESULT_ELEM *result);

static void CopyGroupContentSearchResultElement(_in_ GSA_RESULT_ELEMENT_GROUP_CONTENT *result_elem,
    _out_ GROUP_CONTENT_RESULT_ELEM *result);

static GS_STATUS CopyExtendedInfoFromGSAResult(_in_ GSA_RESULT_ELEMENT_DVR_EVENT *gsa_dvr_result_elem,
    _out_ RECORDED_RESULT_ELEM *result);

static GS_STATUS CopyPDLPropertiesFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ RECORDED_RESULT_ELEM *result);

static GS_STATUS CopyXTVPropertiesFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ RECORDED_RESULT_ELEM *result);

static GS_STATUS CopyDiskContentPropertiesFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ RECORDED_RESULT_ELEM *result);

static void GetEventResolutionFromResultAttributes(_in_ ULONG result_attrib,
    _out_ XSTREAM_DEFINITION_TYPE *event_resolution_type);

static GS_STATUS CopyBookingTypeSpecificPropertiesFromParambag(
    _in_ GSA_RESULT_ELEMENT_DVR_EVENT *gsa_dvr_result_elem, _in_ GSA_DVR_BOOKING_INFO *gsa_booking_info,
    _out_ RECORDED_RESULT_ELEM *result);

static GS_STATUS CopyBookingInfoDetailsFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ GSA_DVR_BOOKING_INFO *booking_details);

static GS_STATUS MapBookingTypeFromBookingInfo(_in_ GSA_DVR_BOOKING_INFO *gsa_booking_info,
    _out_ XTV_BOOKING_TYPE *booking_type);

static GS_STATUS MapRecordStatusFromBookingInfo(_in_ GSA_DVR_BOOKING_INFO *gsa_booking_info,
    _out_ XTV_EVENT_RECORD_STATUS *record_status);

#ifdef FEATURE_MEDIA_EXTENDER
static GS_STATUS GetServerInfoFromDLNALocator(_in_ GSA_LOCATOR *locator,
    _out_ UBYTE *udn, _out_ UBYTE *object_id);

static GS_STATUS CopyParambagInfoToNavItem(_in_ GSA_PARAMETER_BAG param_bag,
    _out_ NAV_UPNP_CDS_ITEM *nav_item);

static GS_STATUS CopyDLNAAudioElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET *gsa_audio, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAImageElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET *gsa_image, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAVideoElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET *gsa_video, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAAudioExtElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT *gsa_audio_ext, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAMusicTrackElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_TRACK *gsa_music_track, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAAudioBroadcastElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_BROADCAST *gsa_aud_broadcast, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAAudioBookElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_BOOK *gsa_audio_book, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAImageExtElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT *gsa_image_ext, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAPhotoElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PHOTO *gsa_photo, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAPersonElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PERSON *gsa_person, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAVideoExtElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT *gsa_video_ext, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAMovieElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MOVIE *gsa_movie, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAVideoBroadcastElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_VIDEO_BROADCAST *gsa_video_broadcast,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAMusicVideoClipElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_VIDEO_CLIP *gsa_music_video_clip,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAPlaylistElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PLAYLIST_ITEM *gsa_playlist, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNATextElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_TEXT_ITEM *gsa_text, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAContainerElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_CONTAINER *gsa_container, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAMusicArtistElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_ARTIST *gsa_music_artist, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAPlaylistContainerElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PLAYLIST_CONTAINER *gsa_playlist_container,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAAlbumElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_ALBUM *gsa_album, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAMusicAlbumElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_ALBUM *gsa_music_album, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAPhotoAlbumElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PHOTO_ALBUM *gsa_photo_album, _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAStorageFolderElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_STORAGE_FOLDER *gsa_storage_folder,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS  CopyDLNAMusicGenreElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_GENRE *gsa_music_genre,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAMovieGenreElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MOVIE_GENRE *gsa_movie_genre,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAGenreElement(_in_ GSA_RESULT_ELEMENT_DLNA_GENRE *gsa_genre,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAStorageVolumeElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_STORAGE_VOLUME *gsa_storage_volume,
    _out_ NAV_OBJECT *nav_obj);

static GS_STATUS CopyDLNAStorageSystemElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_STORAGE_SYSTEM *gsa_storage_system,
    _out_ NAV_OBJECT *nav_obj);

static void CopyDLNASearchResultElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_ASSET *result_elem, _out_ NAV_OBJECT *result);
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static void CopyPurchaseHistorySearchResultElement(_in_ GSA_RESULT_ELEMENT_PURCHASE_HISTORY *result_elem,
    _out_ PURCHASE_HISTORY_RESULT_ELEM *result);
#endif

/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GSRESULTMAP_CopySearchResultElement(_in_ GSA_RESULT_ELEM *result_elem,
    _out_ SEARCH_RESULT_ELEM *result)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    STATUS status = ERROR;

    gs_status = GSUTIL_GetEngineResultTypeFromGSAResultElem(result_elem, &result->result_source_type);
    if (gs_status == GS_STATUS_OK)
    {
        EPGE_DBG(("GSRESULTMAP_CopySearchResultElement: result->result_source_type: [%d]",
            result->result_source_type));

        result->relevency_score = result_elem->relevancy_score;
        EPGE_DBG(("GSRESULTMAP_CopySearchResultElement: result->relevency_score: [%u]",
            result->relevency_score));

        result->is_collapsed = result_elem->is_collapsed;
        EPGE_DBG(("GSRESULTMAP_CopySearchResultElement: result->is_collapsed: [%d]",
            result->is_collapsed));

        if (result->is_collapsed == TRUE)
        {
            result->collapsed_info.collapsed_id =
                (SYSTEMSTRING_Handle)result_elem->collapsed_info.collapse_id;
            EPGE_DBG(("GSRESULTMAP_CopySearchResultElement: result->collapsed_info.collapsed_id: [%x]",
                result->collapsed_info.collapsed_id));
            result->collapsed_info.collapsed_title =
                (SYSTEMSTRING_Handle)result_elem->collapsed_info.collapse_title;
            EPGE_DBG(("GSRESULTMAP_CopySearchResultElement: result->collapsed_info.collapsed_title: [%x]",
                result->collapsed_info.collapsed_title));
        }

        /* get locator using content_identifier */
        status = APPBASE_GetLocatorFromCU((UBYTE*)result_elem->content_identifier,&(result->locator));
        EPGE_DBG(("GSRESULTMAP_CopySearchResultElement() content_identifier: [%s]", result_elem->content_identifier));
        EPGE_DBG(("GSRESULTMAP_CopySearchResultElement() <APPBASE_GetLocatorFromCU status = %d>", status));

        /* Type check for DLNA Asset change & Purchase History is included at present
         * since from GSA result for DLNA item & Purchase History Engine is not getting content
         *identifier.It will be removed once HNDObject locator reference is also
         * brought into AppBase locator structure's union */
        if ((OK == status) || (GSA_RESULT_ELEM_TYPE_DLNA_ASSET == result_elem->type) ||
                (GSA_RESULT_ELEM_TYPE_PURCHASE_HISTORY == result_elem->type))
        {
            switch (result_elem->type)
            {
            case GSA_RESULT_ELEM_TYPE_SI_EVENT:
                CopyBroadcastSearchResultElement(&result_elem->elem.si_info,
                    &result->result_elem.broadcast_result_info);
                break;

            case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
                CopyRecordedSearchResultElement(&result_elem->elem.dvr_info,
                    &result->result_elem.recorded_result_info);
                break;

            case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
                CopyOnDemandSearchResultElement(&result_elem->elem.vod_info,
                    &result->result_elem.on_demand_result_info);
                break;

            case GSA_RESULT_ELEM_TYPE_PDL_ASSET:
                CopyOnDemandSearchResultElement(&result_elem->elem.pdl_info,
                    &result->result_elem.on_demand_result_info);
                break;

            case GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET:
                CopyOnDemandSearchResultElement(&result_elem->elem.catchup_info,
                    &result->result_elem.on_demand_result_info);
                break;

            case GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET:
                CopyOnDemandSearchResultElement(&result_elem->elem.restart_info,
                    &result->result_elem.on_demand_result_info);
                break;

            case GSA_RESULT_ELEM_TYPE_GROUP_CONTENT:
                CopyGroupContentSearchResultElement(&result_elem->elem.group_info,
                    &result->result_elem.group_content_result_info);
                break;

#ifdef FEATURE_MEDIA_EXTENDER
            case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
                CopyDLNASearchResultElement(&result_elem->elem.dlna_info,
                    &result->result_elem.dlna_result_info);
                break;
#endif

#ifdef FEATURE_GSA_PURCHASE_HISTORY
            case GSA_RESULT_ELEM_TYPE_PURCHASE_HISTORY:
                CopyPurchaseHistorySearchResultElement(&result_elem->elem.purchase_record,
                    &result->result_elem.purchase_history_result_info);
                break;
#endif

            default:
                EPGE_ERROR_DBG(("GSRESULTMAP_CopySearchResultElement: Unknown result type passed: [%d]",
                    result_elem->type));
                break;
            }
        }
        else
        {
            gs_status = GS_STATUS_NOT_OK;
        }
    }

    return gs_status;
}

/********************** Static methods. *************************************/
static void CopyBroadcastSearchResultElement(_in_ GSA_RESULT_ELEMENT_SI_EVENT *gsa_result_elem,
    _out_ BROADCAST_RESULT_ELEM *result)
{
    if (gsa_result_elem->result_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->title =
            (SYSTEMSTRING_Handle)gsa_result_elem->result_name.string.system_string;
    }
    else
    {
        EPGE_ERROR_DBG(("CopyBroadcastSearchResultElement: Unknown string type."));
    }

    result->result_attrib = gsa_result_elem->event_flag;
    result->start_time = gsa_result_elem->start_time;
    result->duration = gsa_result_elem->duration;
    result->price = gsa_result_elem->price;
    result->series_id = gsa_result_elem->series_id;
    result->epg_info_bits = gsa_result_elem->epg_info_bits;
    result->main_genre = gsa_result_elem->genre;
    result->sub_genre = gsa_result_elem->sub_genre;
    result->content_bits = gsa_result_elem->content;
    result->parental_rating = gsa_result_elem->parental_rating;
    result->star_rating = gsa_result_elem->star_rating;
    result->year_of_release = gsa_result_elem->year_of_release;
    result->thumbnail_url = (SYSTEMSTRING_Handle)gsa_result_elem->thumbnail_url;

    if (gsa_result_elem->extended_info != GSA_INVALID_HANDLE)
    {
        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                            GSA_SEARCH_SOURCE_SI,
                                            &(result->exhibition_time), sizeof(ULONG));
    }

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("Broadcast Result-------->"));
    EPGE_DBG(("Title: [%x]", result->title));
    EPGE_DBG(("Event Attributes: [%x]", result->result_attrib));
    EPGE_DBG(("Start Time: [%u]", result->start_time));
    EPGE_DBG(("Duration: [%u]", result->duration));
    EPGE_DBG(("Price: [%u]", result->price));
    EPGE_DBG(("SeriesId: [%u]", result->series_id));
    EPGE_DBG(("Info Bits: [%u]", result->epg_info_bits));
    EPGE_DBG(("Main Genre: [%u]", result->main_genre));
    EPGE_DBG(("Sub Genre: [%u]", result->sub_genre));
    EPGE_DBG(("Content Bits: [%x]", result->content_bits));
    EPGE_DBG(("Parental Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Star Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Year Of Release: [%u]", result->year_of_release));
    EPGE_DBG(("Thumbnail URL: [%x]", result->thumbnail_url));
    EPGE_DBG(("Exhibition time: [%lu]", result->exhibition_time));
#endif

}

static void CopyOnDemandSearchResultElement(_in_ GSA_RESULT_ELEMENT_ON_DEMAND_ASSET *gsa_result_elem,
    _out_ ON_DEMAND_RESULT_ELEM *result)
{
    GSA_PLAIN_STRING parent_group_id = {0};

    if (gsa_result_elem->result_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->title = (SYSTEMSTRING_Handle)gsa_result_elem->result_name.string.system_string;
    }
    else
    {
        EPGE_ERROR_DBG(("CopyOnDemandSearchResultElement: Unknown string type."));
    }

    result->result_attrib = gsa_result_elem->asset_flags;
    result->start_time = gsa_result_elem->start_time;
    result->end_time = gsa_result_elem->end_time;
    result->duration = gsa_result_elem->duration;
    result->price = gsa_result_elem->price;
    result->star_rating = gsa_result_elem->star_rating;
    result->rank = gsa_result_elem->rank;
    memcpy(result->epg_info_bits, gsa_result_elem->epg_info_bits, GSA_MAX_EPG_INFO_BITS);
    result->main_genre = gsa_result_elem->genre;
    result->sub_genre = gsa_result_elem->sub_genre;
    result->content_bits = gsa_result_elem->content;
    result->parental_rating = gsa_result_elem->parental_rating;
    result->group_type = gsa_result_elem->group_type;
    result->info_bit_length = gsa_result_elem->epg_info_bits_length;
    result->year_of_release = gsa_result_elem->year_of_release;

    result->thumbnail_url = (SYSTEMSTRING_Handle)gsa_result_elem->thumbnail_url;
    result->cmdc_content_locator_string = gsa_result_elem->cmdc_content_locator;
    result->episode_num = gsa_result_elem->episode_num;
    result->season_num = gsa_result_elem->season_num;

    if (gsa_result_elem->extended_info != GSA_INVALID_HANDLE)
    {
        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                            GSA_SEARCH_SOURCE_VOD,
                                            &(result->exhibition_time), sizeof(ULONG));
        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_EPISODE_TITLE,
                                            GSA_SEARCH_SOURCE_VOD, &(result->episode_title), sizeof(SYSTEMSTRING_Handle));

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                        GSA_PARAM_TYPE_PARENT_GROUP_ID,
                                    GSA_SEARCH_SOURCE_VOD, &parent_group_id,
                                    sizeof(GSA_PLAIN_STRING));
        if (parent_group_id.pString != NULL)
        {
            APPBASE_GetLocatorFromCU(parent_group_id.pString, &(result->parent_locator));
        }

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                        GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST,
                                        GSA_SEARCH_SOURCE_VOD,
                                        &result->classification_keys,
                                        sizeof(GSA_CLASSIFICATION_KEY_LIST));

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                        GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST,
                                        GSA_SEARCH_SOURCE_VOD,
                                        &result->media_list,
                                        sizeof(GSA_ASSET_MEDIA_URL_INFO_LIST));

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                        GSA_PARAM_TYPE_RESULT_LONG_SYNOPSIS,
                                        GSA_SEARCH_SOURCE_VOD,
                                        &(result->long_synopsis),
                                        sizeof(SYSTEMSTRING_Handle));
    }

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("On Demand Result-------->"));
    EPGE_DBG(("Title: [%x]", result->title));
    EPGE_DBG(("Event Attributes: [%x]", result->result_attrib));
    EPGE_DBG(("Start Time: [%u]", result->start_time));
    EPGE_DBG(("Duration: [%u]", result->duration));
    EPGE_DBG(("Price: [%u]", result->price));
    EPGE_DBG(("Main Genre: [%u]", result->main_genre));
    EPGE_DBG(("Sub Genre: [%u]", result->sub_genre));
    EPGE_DBG(("Content Bits: [%x]", result->content_bits));
    EPGE_DBG(("Parental Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Star Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Year Of Release: [%u]", result->year_of_release));
    EPGE_DBG(("End Time: [%u]", result->end_time));
    EPGE_DBG(("Rank: [%u]", result->rank));
    EPGE_DBG(("Group Type: [%u]", result->group_type));
    EPGE_DBG(("Thumbnail URL: [%x]", result->thumbnail_url));
    EPGE_DBG(("Exhibition time: [%u]", result->exhibition_time));
    EPGE_DBG(("Episode Title: [%x]", result->episode_title));
    EPGE_DBG(("Parent identifier string[%s]",parent_group_id.pString));
    EPGE_DBG(("Classification Keys: [%u]", result->classification_keys.num_of_classification_keys));
    EPGE_DBG(("Media URLs: [%u]", result->media_list.num_urls));
    EPGE_DBG(("Long Synopsis: [%x]", result->long_synopsis));
    EPGE_DBG(("Episode Number: [%u]", result->episode_num));
    EPGE_DBG(("Season Number: [%u]", result->season_num));
#endif

}

static void CopyGroupContentSearchResultElement(_in_ GSA_RESULT_ELEMENT_GROUP_CONTENT *result_elem,
    _out_ GROUP_CONTENT_RESULT_ELEM *result)
{

    if (result_elem->result_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->title = (SYSTEMSTRING_Handle)result_elem->result_name.string.system_string;
    }
    else
    {
        EPGE_ERROR_DBG(("CopyGroupContentSearchResultElement: Unknown string type."));
    }

    if (result_elem->parent_locator.type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
    {
        result->parent_group_id = result_elem->parent_locator.locator.locator_handle;
    }
    else
    {
        EPGE_ERROR_DBG(("CopyGroupContentSearchResultElement: Wrong parent locator type passed."));
    }

    if (result_elem->channel_locator.type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
    {
        result->channel_locator =
            (SYSTEMLOCATOR_Handle)result_elem->channel_locator.locator.locator_handle;
    }
    else
    {
        EPGE_DBG(("CopyGroupContentSearchResultElement: Wrong Channel locator type [%d] passed.",
                result_elem->channel_locator.type));
    }

    if (result_elem->sort_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->sort_name = (SYSTEMSTRING_Handle)result_elem->sort_name.string.system_string;
    }

    result->result_attrib = result_elem->attrib_flags;
    result->price = result_elem->price;
    result->rank = result_elem->rank;
    result->series_id = result_elem->series_id;
    memcpy(result->epg_info_bits, result_elem->epg_info_bits, GSA_MAX_EPG_INFO_BITS);
    result->main_genre = result_elem->genre;
    result->sub_genre = result_elem->sub_genre;
    result->content_bits = result_elem->content;
    result->star_rating = result_elem->star_rating;
    result->parental_rating = result_elem->parental_rating;
    result->year_of_release = result_elem->year_of_release;
    result->info_bit_length = result_elem->epg_info_bits_length;
    result->group_type = result_elem->group_type;
    result->season_num = result_elem->season_num;
    result->nb_members = result_elem->nb_members;
    result->thumbnail_url = (SYSTEMSTRING_Handle)result_elem->thumbnail_url;
    result->cmdc_content_locator_string = result_elem->cmdc_content_locator;

    if (result_elem->extended_info != GSA_INVALID_HANDLE)
    {
        /* Below properties will be available for DVR Groups only. */
        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_DVR_SIGNUP_RETENTION_FLAG,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &(result->lock_status), sizeof(ULONG));

        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_RECORDED_DURATION,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &(result->recorded_duration), sizeof(ULONG));

        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &(result->channel_number), sizeof(ULONG));

        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_EXHIBITION_TIME,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &(result->exhibition_time), sizeof(ULONG));

        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_CHANNEL_NAME,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &(result->channel_name), sizeof(SYSTEMSTRING_Handle));

        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &result->classification_keys,
                                        sizeof(GSA_CLASSIFICATION_KEY_LIST));

        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &result->media_list,
                                        sizeof(GSA_ASSET_MEDIA_URL_INFO_LIST));

        GSUTIL_GetParameterFromParambag(result_elem->extended_info,
                                        GSA_PARAM_TYPE_EXTENDED_DESCRIPTION,
                                        GSA_SEARCH_SOURCE_GROUP,
                                        &result->ext_desc_info,
                                        sizeof(GSA_EXTENDED_DESCRIPTION_LIST));
    }

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("GROUP CONTENT RESULTS-------->"));
    EPGE_DBG(("Title: [%x]", result->title));
    EPGE_DBG(("Parent Group Id: [%x]", result->parent_group_id));
    EPGE_DBG(("Event Attributes: [%x]", result->result_attrib));
    EPGE_DBG(("Price: [%u]", result->price));
    EPGE_DBG(("Rank: [%u]", result->rank));
    EPGE_DBG(("Main Genre: [%u]", result->main_genre));
    EPGE_DBG(("Sub Genre: [%u]", result->sub_genre));
    EPGE_DBG(("Content Bits: [%x]", result->content_bits));
    EPGE_DBG(("Star Rating: [%u]", result->star_rating));
    EPGE_DBG(("Parental Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Year Of Release: [%u]", result->year_of_release));
    EPGE_DBG(("Group Type: [%u]", result->group_type));
    EPGE_DBG(("Season number: [%u]", result->season_num));
    EPGE_DBG(("Number of members: [%u]", result->nb_members));
    EPGE_DBG(("Thumbnail URL: [%x]", result->thumbnail_url));
    EPGE_DBG(("Recorded Duration: [%x]", result->recorded_duration));
    EPGE_DBG(("Logical Channel Number: [%d]", result->channel_number));
    EPGE_DBG(("Exhibiton time: [%lu]", result->exhibition_time));
    EPGE_DBG(("Channel Name: [%x]", result->channel_name));
#endif

}

static void CopyRecordedSearchResultElement(_in_ GSA_RESULT_ELEMENT_DVR_EVENT *gsa_result_elem,
    _out_ RECORDED_RESULT_ELEM *result)
{
    GSA_PLAIN_STRING parent_group_id = {0};

    if (gsa_result_elem->result_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->title = (SYSTEMSTRING_Handle)gsa_result_elem->result_name.string.system_string;
    }
    else
    {
        EPGE_ERROR_DBG(("CopyRecordedSearchResultElement: Unknown string type."));
    }

    if (gsa_result_elem->channel_locator.type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
    {
        result->channel_locator =
            (SYSTEMLOCATOR_Handle)gsa_result_elem->channel_locator.locator.locator_handle;
    }
    else
    {
        EPGE_DBG(("CopyRecordedSearchResultElement: Wrong Channel locator type passed."));
    }

    result->result_attrib = gsa_result_elem->dvr_flag;
    result->recorded_time = gsa_result_elem->recorded_time;
    result->duration = gsa_result_elem->duration;
    result->price = gsa_result_elem->price;
    result->series_id = gsa_result_elem->series_id;
    result->epg_info_bits = gsa_result_elem->epg_info_bits;
    result->main_genre = gsa_result_elem->genre;
    result->sub_genre = gsa_result_elem->sub_genre;
    result->content_bits = gsa_result_elem->content;
    result->parental_rating = gsa_result_elem->parental_rating;
    result->star_rating = gsa_result_elem->star_rating;
    result->year_of_release = gsa_result_elem->year_of_release;

    result->thumbnail_url = (SYSTEMSTRING_Handle)gsa_result_elem->thumbnail_url;
    result->content_status = gsa_result_elem->content_status;
    result->episode_num = gsa_result_elem->episode_num;
    result->season_num = gsa_result_elem->season_num;

    if (gsa_result_elem->extended_info != GSA_INVALID_HANDLE)
    {
        /* Below 2 properties will be available for local DVR content also. */
        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_SCHEDULED_START_TIME,
                                            GSA_SEARCH_SOURCE_DVR,
                                            &(result->sch_start_time), sizeof(ULONG));
        EPGE_DBG(("CopyRecordedSearchResultElement: GSA_PARAM_TYPE_SCHEDULED_START_TIME [%lu]",
            result->sch_start_time));

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_SCHEDULED_DURATION,
                                            GSA_SEARCH_SOURCE_DVR,
                                            &(result->sch_duration), sizeof(ULONG));
        EPGE_DBG(("CopyRecordedSearchResultElement: GSA_PARAM_TYPE_SCHEDULED_DURATION [%lu]",
            result->sch_duration));

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_EXPIRATION_TIME,
                                            GSA_SEARCH_SOURCE_DVR,
                                            &(result->expiration_date_time), sizeof(ULONG));
        EPGE_DBG(("CopyRecordedSearchResultElement: GSA_PARAM_TYPE_EXPIRATION_TIME [%lu]",
            result->expiration_date_time));

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                            GSA_SEARCH_SOURCE_DVR,
                                            &(result->exhibition_time), sizeof(ULONG));
        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                            GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE,
                                            GSA_SEARCH_SOURCE_DVR,
                                            &(result->offer_type), sizeof(ULONG));

        /* This is specifically for non-local DVR content. */
        CopyExtendedInfoFromGSAResult(gsa_result_elem, result);

        GSUTIL_GetParameterFromParambag(gsa_result_elem->extended_info,
                                        GSA_PARAM_TYPE_PARENT_GROUP_ID,
                                    GSA_SEARCH_SOURCE_DVR, &parent_group_id,
                                    sizeof(GSA_PLAIN_STRING));
        EPGE_DBG(("Parent Group ID: %s len[%d]",parent_group_id.pString,parent_group_id.string_len));
        if (parent_group_id.pString != NULL)
        {
            APPBASE_GetLocatorFromCU(parent_group_id.pString, &(result->parent_locator));
        }
    }

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("Recorded Result-------->"));
    EPGE_DBG(("Title: [%x]", result->title));
    EPGE_DBG(("Event Attributes: [%x]", result->result_attrib));
    EPGE_DBG(("Recorded Time: [%u]", result->recorded_time));
    EPGE_DBG(("Recorded Duration: [%u]", result->duration));
    EPGE_DBG(("Scheduled Start Time: [%u]", result->sch_start_time));
    EPGE_DBG(("Scheduled Duration: [%u]", result->sch_duration));
    EPGE_DBG(("Price: [%u]", result->price));
    EPGE_DBG(("SeriesId: [%u]", result->series_id));
    EPGE_DBG(("Info Bits: [%x]", result->epg_info_bits));
    EPGE_DBG(("Main Genre: [%u]", result->main_genre));
    EPGE_DBG(("Sub Genre: [%u]", result->sub_genre));
    EPGE_DBG(("Content Bits: [%u]", result->content_bits));
    EPGE_DBG(("Parental Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Star Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Year Of Release: [%u]", result->year_of_release));
    EPGE_DBG(("Thumbnail URL: [%x]", result->thumbnail_url));
    EPGE_DBG(("Booking Type: [%u]", result->booking_type));
    EPGE_DBG(("Record Status: [%d]", result->event_status.record_status));
    EPGE_DBG(("Viewed: [%d]", result->is_viewed));
    EPGE_DBG(("Stored: [%d]", result->is_resident));
    EPGE_DBG(("Event Resolution Type: [%d]", result->event_resolution_type));
    EPGE_DBG(("Channel Number: [%d]", result->channel_number));
    EPGE_DBG(("Channel Name: [%x]", result->channel_name));
    EPGE_DBG(("Expiration Time: [%u]", result->expiration_date_time));
    EPGE_DBG(("Exbhibition time: [%lu]", result->exhibition_time));
    EPGE_DBG(("Episode Number: [%u]", result->episode_num));
    EPGE_DBG(("Season Number: [%u]", result->season_num));
#endif

}

static GS_STATUS CopyExtendedInfoFromGSAResult(_in_ GSA_RESULT_ELEMENT_DVR_EVENT *gsa_dvr_result_elem,
    _out_ RECORDED_RESULT_ELEM *result)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GSA_DVR_BOOKING_INFO gsa_dvr_booking_info = {0};

    /* Get the GSA booking info from GSA result. */
    CopyBookingInfoDetailsFromParamBag(gsa_dvr_result_elem->extended_info,
        &gsa_dvr_booking_info);

    /* Get the content status from GSA result. */
    gsa_dvr_booking_info.content_status = gsa_dvr_result_elem->content_status;

    /* Map Booking Type */
    status = MapBookingTypeFromBookingInfo(&gsa_dvr_booking_info, &(result->booking_type));
    EPGE_DBG(("CopyExtendedInfoFromGSAResult: Booking Type [%d]", result->booking_type));

    /*Copy disk content properties */
    status |= CopyDiskContentPropertiesFromParamBag(gsa_dvr_result_elem->extended_info,
        result);

    status |= CopyBookingTypeSpecificPropertiesFromParambag(gsa_dvr_result_elem, &gsa_dvr_booking_info, result);

    EPGE_DBG(("CopyExtendedInfoFromGSAResult: Return status [%d]", status));
    return status;
}

static GS_STATUS CopyPDLPropertiesFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ RECORDED_RESULT_ELEM *result)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    status = GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &(result->event_status.download_status),
                                        sizeof(GSA_PDL_DOWNLOAD_STATUS));
    EPGE_DBG(("CopyPDLPropertiesFromParamBag: GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS [%d] status [%d]",
        result->event_status.download_status, status));

    status |= GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &(result->content_classification_type),
                                        sizeof(GSA_CONTENT_CLASSIFICATION_TYPE));
    EPGE_DBG(("CopyPDLPropertiesFromParamBag: GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE [%d] status [%d]",
        result->content_classification_type, status));

    return status;
}

static GS_STATUS CopyXTVPropertiesFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ RECORDED_RESULT_ELEM *result)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    ULONG channel_num = 0;

    status = GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_CHANNEL_NAME,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &(result->channel_name), sizeof(SYSTEMSTRING_Handle));
    EPGE_DBG(("CopyXTVPropertiesFromParamBag: GSA_PARAM_TYPE_CHANNEL_NAME [%x] status [%d]",
        result->channel_name, status));

    status |= GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &channel_num, sizeof(ULONG));

    /* ULive01936482 */
    result->channel_number = (USHORT)channel_num;

    EPGE_DBG(("CopyXTVPropertiesFromParamBag: GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER [%u] status [%x]",
        result->channel_number, status));

    EPGE_DBG(("CopyXTVPropertiesFromParamBag: Return status [%d]", status));
    return status;
}

static GS_STATUS CopyDiskContentPropertiesFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ RECORDED_RESULT_ELEM *result)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    GetEventResolutionFromResultAttributes(result->result_attrib, &(result->event_resolution_type));

    status = GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_SERVICE_TYPE,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &(result->service_type), sizeof(GSA_SERVICE_TYPE));
    EPGE_DBG(("CopyDiskContentPropertiesFromParamBag: GSA_PARAM_TYPE_SERVICE_TYPE [%d] status [%d]",
        result->service_type, status));

    status |= GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &(result->is_viewed), sizeof(BOOLEAN));
    EPGE_DBG(("CopyDiskContentPropertiesFromParamBag: GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG [%d] status [%d]",
        result->is_viewed, status));

    status |= GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_DVR_KEEP_FLAG,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &(result->is_resident), sizeof(BOOLEAN));
    EPGE_DBG(("CopyDiskContentPropertiesFromParamBag: GSA_PARAM_TYPE_DVR_KEEP_FLAG [%d]  status [%d]",
        result->is_resident, status));

    status |= GSUTIL_GetParameterFromParambag(param_bag,
                                        GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE,
                                        GSA_SEARCH_SOURCE_DVR,
                                        &(result->disk_estimated_size), sizeof(ULONG));
    EPGE_DBG(("CopyDiskContentPropertiesFromParamBag: GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE [%lu] status [%d]",
        result->disk_estimated_size, status));

    CopyXTVPropertiesFromParamBag(param_bag, result);

    EPGE_DBG(("CopyDiskContentPropertiesFromParamBag: Return status [%d]", status));
    return status;
}

static void GetEventResolutionFromResultAttributes(_in_ ULONG result_attrib,
    _out_ XSTREAM_DEFINITION_TYPE *event_resolution_type)
{
    EPGE_DBG(("GetEventResolutionFromResultAttributes: result_attrib [%lu]", result_attrib));

    if (result_attrib & GSA_RESULT_ATTRIB_SD)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
    }
    else if (result_attrib & GSA_RESULT_ATTRIB_HD)
    {
         *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
    }
    else if (result_attrib & GSA_RESULT_ATTRIB_3D)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
    }
    else if (result_attrib & GSA_RESULT_ATTRIB_UHD_4K)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K;
    }
    else if (result_attrib & GSA_RESULT_ATTRIB_UHD_HDR10)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10;
    }
    else if (result_attrib & GSA_RESULT_ATTRIB_UHD_HDR10_PLUS)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS;
    }
    else if (result_attrib & GSA_RESULT_ATTRIB_UHD_HLG)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG;
    }
    else
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_UNDEF;
    }
    EPGE_DBG(("GetEventResolutionFromResultAttributes: event_resolution_type [%ld]", *event_resolution_type));
}

static GS_STATUS CopyBookingInfoDetailsFromParamBag(_in_ GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
    _out_ GSA_DVR_BOOKING_INFO *booking_details)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    status = GSUTIL_GetParameterFromParambag(param_bag,
                                      GSA_PARAM_TYPE_DVR_BOOKING_TYPE,
                                      GSA_SEARCH_SOURCE_DVR,
                                      &(booking_details->booking_type), sizeof(GSA_DVR_BOOKING_TYPE));
    EPGE_DBG(("CopyBookingInfoDetailsFromParamBag: GSA_PARAM_TYPE_DVR_BOOKING_TYPE status[%x]",
        status));

    status |= GSUTIL_GetParameterFromParambag(param_bag,
                                       GSA_PARAM_TYPE_DVR_BOOKING_MODE,
                                       GSA_SEARCH_SOURCE_DVR,
                                       &(booking_details->booking_mode), sizeof(GSA_DVR_BOOKING_MODE));
    EPGE_DBG(("CopyBookingInfoDetailsFromParamBag: GSA_PARAM_TYPE_DVR_BOOKING_MODE status[%x]",
        status));

    status |= GSUTIL_GetParameterFromParambag(param_bag,
                                       GSA_PARAM_TYPE_DVR_BOOKING_SOURCE,
                                       GSA_SEARCH_SOURCE_DVR,
                                       &(booking_details->booking_source), sizeof(GSA_DVR_BOOKING_SOURCE));
    EPGE_DBG(("CopyBookingInfoDetailsFromParamBag: GSA_PARAM_TYPE_DVR_BOOKING_SOURCE status[%x]",
        status));

    EPGE_DBG(("CopyBookingInfoDetailsFromParamBag: Booking Type[%x], Booking Mode[%x], Booking Source[%x]," \
              " Return Status[%x]",
              booking_details->booking_type, booking_details->booking_mode, booking_details->booking_source,
              status));

    return status;
}

static GS_STATUS CopyBookingTypeSpecificPropertiesFromParambag(
    _in_ GSA_RESULT_ELEMENT_DVR_EVENT *gsa_dvr_result_elem, _in_ GSA_DVR_BOOKING_INFO *gsa_dvr_booking_info,
    _out_ RECORDED_RESULT_ELEM *result)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    switch (result->booking_type)
    {
        case XTV_BOOKING_TYPE_SCHEDULE_REMIND:
        case XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND:
            EPGE_DBG(("CopyBookingTypeSpecificPropertiesFromParambag: Booking Type - Reminder"));
            status = GSUTIL_GetParameterFromParambag(gsa_dvr_result_elem->extended_info,
                                                GSA_PARAM_TYPE_DVR_REMINDER_STATUS,
                                                GSA_SEARCH_SOURCE_DVR,
                                                &(result->event_status.remind_status), sizeof(GSA_DVR_REMINDER_STATUS));
            EPGE_DBG(("CopyBookingTypeSpecificPropertiesFromParambag: GSA_PARAM_TYPE_DVR_REMINDER_STATUS [%d] status [%d]",
                result->event_status.remind_status, status));
            break;

        case XTV_BOOKING_TYPE_SCHEDULE_RECORD:
        case XTV_BOOKING_TYPE_MANUAL_RECORD:
        case XTV_BOOKING_TYPE_SERIES:
        case XTV_BOOKING_TYPE_XPUSH:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD:
        case XTV_BOOKING_TYPE_PRIME:
            gsa_dvr_booking_info->status.record_status = gsa_dvr_result_elem->record_status;

            MapRecordStatusFromBookingInfo(gsa_dvr_booking_info,&(result->event_status.record_status));
            EPGE_DBG(("CopyBookingTypeSpecificPropertiesFromParambag: Record Status [%d]",
                result->event_status.record_status));
            status = GS_STATUS_OK;
            break;

        case XTV_BOOKING_TYPE_CONTENT_DOWNLOAD:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD:
            status = CopyPDLPropertiesFromParamBag(gsa_dvr_result_elem->extended_info,
                result);
            break;

        default:
            EPGE_DBG(("CopyBookingTypeSpecificPropertiesFromParambag: Unsupported Booking Type!"));
            break;
    }
    return status;
}

static GS_STATUS MapRecordStatusFromBookingInfo(_in_ GSA_DVR_BOOKING_INFO *gsa_booking_info,
    _out_ XTV_EVENT_RECORD_STATUS *record_status)
{
    GS_STATUS status = GS_STATUS_OK;
    *record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

    switch (gsa_booking_info->status.record_status)
    {
        case GSA_DVR_RECORD_STATUS_BOOKED:
        case GSA_DVR_RECORD_STATUS_STARTING:
            if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_NO_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_RECORD;
            }
            else if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_ALL_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
            }
            else if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case GSA_DVR_RECORD_STATUS_IN_PROGRESS:
        case GSA_DVR_RECORD_STATUS_STOPPING:
            if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_ALL_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_RECORDING;
            }
            else if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING;
            }
            break;

        case GSA_DVR_RECORD_STATUS_COMPLETED:
            if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_ALL_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
            }
            else if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case GSA_DVR_RECORD_STATUS_SUSPENDED:
            if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_NO_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_FAILED;
            }
            else if (gsa_booking_info->content_status == GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT)
            {
                *record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case GSA_DVR_RECORD_STATUS_FAILED:
            *record_status = XTV_EVENT_RECORD_STATUS_FAILED;
            break;

        default:
            EPGE_ERROR_DBG(("MapRecordStatusFromBookingInfo: Undefined record status!"));
            status = GS_STATUS_NOT_OK;
            break;
    }
    EPGE_DBG(("MapRecordStatusFromBookingInfo: Record status returned is [%d]", *record_status));
    return status;
}

static GS_STATUS MapBookingTypeFromBookingInfo(_in_ GSA_DVR_BOOKING_INFO *gsa_booking_info,
    _out_ XTV_BOOKING_TYPE *booking_type)
{
    GS_STATUS status = GS_STATUS_OK;
    *booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    EPGE_DBG(("MapBookingTypeFromBookingInfo: gsa_booking_info->booking_mode [%d]", gsa_booking_info->booking_mode));
    switch(gsa_booking_info->booking_mode)
    {
        case GSA_DVR_BOOKING_MODE_TIME_BASE:
            if ((gsa_booking_info->booking_type == GSA_DVR_BOOKING_TYPE_RECORDING) &&
                    ((gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_USER) ||
                    (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_TIME_BASE_SIGNUP)))
                {
                    *booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
                }
                break;

        case GSA_DVR_BOOKING_MODE_CONTENT_DOWNLOAD:
            if (gsa_booking_info->booking_type == GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD)
            {
                if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_USER)
                {
                    *booking_type = XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;
                }
                else if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_REMOTE)
                {
                    *booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD;
                }
            }
            break;

        case GSA_DVR_BOOKING_MODE_EVENT_BASE:
            if (gsa_booking_info->booking_type == GSA_DVR_BOOKING_TYPE_RECORDING)
            {
                if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_USER)
                {
                    *booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
                }
                else if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_REMOTE)
                {
                    *booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD;
                }
                else if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP)
                {
                    *booking_type = XTV_BOOKING_TYPE_SERIES;
                }
                else if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP)
                {
                    *booking_type = XTV_BOOKING_TYPE_XPUSH;
                }
            }
            else if (gsa_booking_info->booking_type == GSA_DVR_BOOKING_TYPE_REMINDER)
            {
                if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_USER)
                {
                    *booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
                }
                else if (gsa_booking_info->booking_source == GSA_DVR_BOOKING_SOURCE_REMOTE)
                {
                    *booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND;
                }
            }
            else if (GSA_DVR_BOOKING_TYPE_PRIME == gsa_booking_info->booking_type)
            {
                *booking_type = XTV_BOOKING_TYPE_PRIME;
            }
            break;

        default:
                EPGE_ERROR_DBG(("MapBookingTypeFromBookingInfo: Invalid booking mode!"));
                status = GS_STATUS_NOT_OK;
            break;
    }
    EPGE_DBG(("MapBookingTypeFromBookingInfo: Booking Type returned is [%d]", *booking_type));
    return status;
}

#ifdef FEATURE_MEDIA_EXTENDER
static GS_STATUS CopyParambagInfoToNavItem(_in_ GSA_PARAMETER_BAG param_bag,
    _out_ NAV_UPNP_CDS_ITEM *nav_item)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    STATUS status = ERROR;
    SYSTEMSTRING_Handle string_hndl = SYSTEMSTRING_NULL_HANDLE;
    GSA_LOCATOR loc = {0};

    gs_status = GSUTIL_GetParameterFromParambag(param_bag,
                    GSA_RESULT_PARAM_TYPE_ALBUMART_URL, GSA_SEARCH_SOURCE_DLNA,
                    &loc, sizeof(GSA_LOCATOR));
    gs_status |= GSUTIL_GetCByteArrayFromSysLocator(&loc, NAV_MAX_STR_LEN,
                    SYSTEMLOCATOR_PROPID_S_URI, nav_item->albumArtURI);

    memset(&loc, 0, sizeof(GSA_LOCATOR));

    gs_status |= GSUTIL_GetParameterFromParambag(param_bag, GSA_RESULT_PARAM_TYPE_ICON_URL,
                    GSA_SEARCH_SOURCE_DLNA, &loc, sizeof(GSA_LOCATOR));
    gs_status |= GSUTIL_GetCByteArrayFromSysLocator(&loc, NAV_MAX_STR_LEN,
                    SYSTEMLOCATOR_PROPID_S_URI, nav_item->object.icon);

    gs_status |= GSUTIL_GetParameterFromParambag(param_bag, GSA_RESULT_PARAM_TYPE_DLNA_PARENT_ID,
                    GSA_SEARCH_SOURCE_DLNA, &string_hndl, 0);
    status = ENGAPICmcUtilGetCByteArrayFromSystemString(string_hndl,
                    nav_item->object.parent_id, NAV_MAX_STR_LEN);

    gs_status |= GSUTIL_GetParameterFromParambag(param_bag,
                    GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT, GSA_SEARCH_SOURCE_DLNA,
                    &(nav_item->object.rating), 0);

    if ((gs_status != GS_STATUS_OK) || (status != OK))
    {
        gs_status = GS_STATUS_NOT_OK;
    }

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("albumArtURI: [%s]", nav_item->albumArtURI));
    EPGE_DBG(("icon: [%s]", nav_item->object.icon));
    EPGE_DBG(("parent_id: [%s]", nav_item->object.parent_id));
    EPGE_DBG(("rating: [%d]", nav_item->object.rating));
#endif

    EPGE_DBG(("CopyParambagInfoToNavItem gs_status:[%d]", gs_status));

    return gs_status;
}

static GS_STATUS CopyDLNAAudioElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET *gsa_audio, _out_ NAV_OBJECT *nav_obj)
{
   GS_STATUS status = GS_STATUS_NOT_OK;
   NAV_UPNP_CDS_AUDIO_ITEM *nav_audio = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNAAudioElement Result-------->"));
#endif

    nav_audio = &(nav_obj->generic_object.audio_item);
    nav_audio->duration = gsa_audio->duration;

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_audio->title.string.system_string,
        nav_audio->item.object.title, NAV_MAX_STR_LEN);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_audio->composer.string.system_string,
        nav_audio->item.object.creator, NAV_MAX_STR_LEN);

    /* Core wil be passing only one element in the array, hence retrieving zero th element  */
    if ((gsa_audio->nb_genres > 0) && (gsa_audio->pGenres != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_audio->pGenres[0].string.system_string,
            nav_audio->genre, NAV_MAX_STR_LEN);
    }

    status = GetServerInfoFromDLNALocator(&(gsa_audio->locator), nav_obj->udn ,
                nav_audio->item.object.id);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("title: [%s]", nav_audio->item.object.title));
    EPGE_DBG(("creator: [%s]", nav_audio->item.object.creator));
    EPGE_DBG(("genre: [%s]", nav_audio->genre));
    EPGE_DBG(("nb_genres: [%u]", gsa_audio->nb_genres));
    EPGE_DBG(("duration: [%u]", nav_audio->duration));
#endif

    EPGE_DBG(("CopyDLNAAudioElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAImageElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET *gsa_image, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_IMAGE_ITEM *nav_image = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNAImageElement Result-------->"));
#endif

    nav_image = &(nav_obj->generic_object.image_item);

    ENGAPIAppBaseConvertMJDToYYMMDDString(gsa_image->date, nav_image->date);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_image->result_name.string.system_string,
        nav_image->item.object.title, NAV_MAX_STR_LEN);

    status = GetServerInfoFromDLNALocator(&(gsa_image->locator), nav_obj->udn,
                        nav_image->item.object.id);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("date: [%u]", nav_image->date));
    EPGE_DBG(("title: [%s]", nav_image->item.object.title));
#endif

    EPGE_DBG(("CopyDLNAImageElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAVideoElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET *gsa_video, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_VIDEO_ITEM *nav_video = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAVideoElement Result-------->"));
#endif

    nav_video = &(nav_obj->generic_object.video_item);

    nav_video->duration = gsa_video->duration;

    ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_video->result_name.string.system_string,
            nav_video->item.object.title, NAV_MAX_STR_LEN);
    ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_video->synopsis.string.system_string,
            nav_video->description, NAV_MAX_STR_LEN);

    /* Core wil be passing only one element in the array, hence retrieving zero th element  */
    if ((gsa_video->nb_directors > 0) && (gsa_video->pDirectors != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_video->pDirectors[0].string.system_string,
            nav_video->director, NAV_MAX_STR_LEN);
    }

    if ((gsa_video->nb_actors > 0) && (gsa_video->pActors != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_video->pActors[0].string.system_string,
            nav_video->actor, NAV_MAX_STR_LEN);
    }

    if ((gsa_video->nb_genres > 0) && (gsa_video->pGenres != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_video->pGenres[0].string.system_string,
            nav_video->genre, NAV_MAX_STR_LEN);
    }

    status = GetServerInfoFromDLNALocator(&gsa_video->locator, nav_obj->udn ,
                nav_video->item.object.id);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("title: [%s]", nav_video->item.object.title));
    EPGE_DBG(("genre: [%s]", nav_video->genre));
    EPGE_DBG(("actor: [%s]", nav_video->actor));
    EPGE_DBG(("duration: [%u]", nav_video->duration));
    EPGE_DBG(("director: [%s]", nav_video->director));
    EPGE_DBG(("description: [%s]", nav_video->description));
#endif

    EPGE_DBG(("CopyDLNAVideoElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAAudioExtElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT *gsa_audio_ext, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_AUDIO_ITEM *nav_audio = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAAudioExtElement Result--------->"));
#endif

    nav_audio = &(nav_obj->generic_object.audio_item);

    CopyParambagInfoToNavItem(gsa_audio_ext->extended_info, &(nav_audio->item));

    status = CopyDLNAAudioElement(&(gsa_audio_ext->audio_asset_prop), nav_obj);

    EPGE_DBG(("CopyDLNAAudioExtElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAMusicTrackElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_TRACK *gsa_music_track, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_MUSIC_TRACK *nav_music_track = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET *audio_asset_prop = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAMusicTrackElement Result--------->"));
#endif

    nav_music_track = &(nav_obj->generic_object.music_track);
    audio_asset_prop = &(gsa_music_track->audio_asset_prop.audio_asset_prop);

    status = CopyDLNAAudioExtElement(&(gsa_music_track->audio_asset_prop),
            nav_obj);

    ENGAPIAppBaseConvertMJDToYYMMDDString(audio_asset_prop->date, nav_music_track->date);

    if ((audio_asset_prop->nb_artists > 0) && (audio_asset_prop->pArtists != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            audio_asset_prop->pArtists[0].string.system_string,
            nav_music_track->artist, NAV_MAX_STR_LEN);
    }

    if ((audio_asset_prop->nb_albums> 0) && (audio_asset_prop->pAlbums!= NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            audio_asset_prop->pAlbums[0].string.system_string,
            nav_music_track->album, NAV_MAX_STR_LEN);
    }

    GSUTIL_GetParameterFromParambag(gsa_music_track->audio_asset_prop.extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA,
        &handle, 0);
    ENGAPICmcUtilGetCByteArrayFromSystemString(handle,
        nav_music_track->time, NAV_MAX_STR_LEN);

    (void)sprintf((char *)nav_music_track->original_track_number, "%d",
            audio_asset_prop->track_number);

#ifdef GLOBAL_SEARCH_DEBUG
   EPGE_DBG(("original_track_number: [%s]", nav_music_track->original_track_number));
   EPGE_DBG(("time: [%s]", nav_music_track->time));
   EPGE_DBG(("album: [%s]", nav_music_track->album));
   EPGE_DBG(("artist: [%s]", nav_music_track->artist));
   EPGE_DBG(("date: [%s]", nav_music_track->date));
#endif

    EPGE_DBG(("CopyDLNAMusicTrackElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAAudioBroadcastElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_BROADCAST *gsa_aud_broadcast,
    _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_AUDIO_BROADCAST *nav_audio_broadcast = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAAudioBroadcastElement Result--------->"));
#endif

    nav_audio_broadcast = &(nav_obj->generic_object.audio_broadcast);

    status = CopyDLNAAudioExtElement(&(gsa_aud_broadcast->audio_asset_prop),
        nav_obj);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_aud_broadcast->radio_station_id.string.system_string,
        nav_audio_broadcast->radio_station_id, NAV_MAX_STR_LEN);
    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_aud_broadcast->radio_band.string.system_string,
        nav_audio_broadcast->radio_band, NAV_MAX_STR_LEN);

    (void)sprintf((char *)nav_audio_broadcast->channel_num,
                       "%d", gsa_aud_broadcast->channel_Nr);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("channel_Nr: [%s]", nav_audio_broadcast->channel_num));
    EPGE_DBG(("radio_band: [%s]", nav_audio_broadcast->radio_band));
    EPGE_DBG(("radio_station_id: [%s]", nav_audio_broadcast->radio_station_id));
#endif

    EPGE_DBG(("CopyDLNAAudioBroadcastElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAAudioBookElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_AUDIO_BOOK *gsa_audio_book, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_AUDIO_BOOK *nav_audio_book = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAAudioBookElement Result--------->"));
#endif

    nav_audio_book = &(nav_obj->generic_object.audio_book);

    status = CopyDLNAAudioExtElement(&(gsa_audio_book->audio_asset_prop), nav_obj);

    ENGAPIAppBaseConvertMJDToYYMMDDString(gsa_audio_book->audio_asset_prop.audio_asset_prop.date,
        nav_audio_book->date);

    GSUTIL_GetParameterFromParambag(gsa_audio_book->audio_asset_prop.extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA,
        &handle, 0);

    ENGAPICmcUtilGetCByteArrayFromSystemString(handle,
        nav_audio_book->time, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("date: [%s]", nav_audio_book->date));
    EPGE_DBG(("time: [%s]", nav_audio_book->time));
#endif

    EPGE_DBG(("CopyDLNAAudioBookElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAImageExtElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT *gsa_image_ext, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_IMAGE_ITEM *nav_image = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAImageExtElement Result--------->"));
#endif

    nav_image = &(nav_obj->generic_object.image_item);

    status = CopyDLNAImageElement(&(gsa_image_ext->image_asset_prop), nav_obj);

    CopyParambagInfoToNavItem(gsa_image_ext->extended_info, &(nav_image->item));

    GSUTIL_GetParameterFromParambag(gsa_image_ext->extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA,
        &handle, 0);

    ENGAPICmcUtilGetCByteArrayFromSystemString(handle,
        nav_image->time, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("time: [%s]", nav_image->time));
#endif

    EPGE_DBG(("CopyDLNAImageExtElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAPhotoElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PHOTO *gsa_photo, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAPhotoElement Result--------->"));
#endif

    status = CopyDLNAImageExtElement(&(gsa_photo->image_asset_prop), nav_obj);

    EPGE_DBG(("CopyDLNAPhotoElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAPersonElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PERSON *gsa_person, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAPersonElement Result--------->"));
#endif

    status = CopyDLNAContainerElement(&(gsa_person->container_prop), nav_obj);

    EPGE_DBG(("CopyDLNAPersonElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAVideoExtElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT *gsa_video_ext, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAVideoExtElement Result--------->"));
#endif

    status = CopyDLNAVideoElement(&(gsa_video_ext->video_asset_prop), nav_obj);

    CopyParambagInfoToNavItem(gsa_video_ext->extended_info,
                    &(nav_obj->generic_object.video_item.item));

    EPGE_DBG(("CopyDLNAVideoExtElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAMovieElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MOVIE *gsa_movie, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAMovieElement Result----->"));
#endif

    status = CopyDLNAVideoExtElement(&(gsa_movie->video_asset_prop), nav_obj);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        gsa_movie->channel_name.string.system_string,
        nav_obj->generic_object.movie.channel_name, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("channel_name: [%s]", nav_obj->generic_object.movie.channel_name));
#endif

    EPGE_DBG(("CopyDLNAMovieElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAVideoBroadcastElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_VIDEO_BROADCAST *gsa_video_broadcast,
    _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAVideoBroadcastElement Result------>"));
#endif

    status = CopyDLNAVideoExtElement(&(gsa_video_broadcast->video_asset_prop),
                nav_obj);

    (void)sprintf((char *)nav_obj->generic_object.video_broadcast.channel_number,
                       "%d", gsa_video_broadcast->channel_Nr);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("channel_number: [%s]", nav_obj->generic_object.video_broadcast.channel_number));
#endif

    EPGE_DBG(("CopyDLNAVideoBroadcastElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAMusicVideoClipElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_VIDEO_CLIP *gsa_music_video_clip,
    _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_MUSIC_VIDEOCLIP *nav_music_viceo_clip = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAMusicVideoClipElement Result------>"));
#endif

    nav_music_viceo_clip = &(nav_obj->generic_object.music_videoclip);

    status = CopyDLNAVideoExtElement(&(gsa_music_video_clip->video_asset_prop),
                nav_obj);

    ENGAPIAppBaseConvertMJDToYYMMDDString(
        gsa_music_video_clip->video_asset_prop.video_asset_prop.date,
        nav_music_viceo_clip->date);

    GSUTIL_GetParameterFromParambag(gsa_music_video_clip->video_asset_prop.extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA,
        &handle, 0);

    ENGAPICmcUtilGetCByteArrayFromSystemString(handle,
        nav_music_viceo_clip->time, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("time: [%s]", nav_music_viceo_clip->time));
    EPGE_DBG(("date: [%s]", nav_music_viceo_clip->date));
#endif

    EPGE_DBG(("CopyDLNAMusicVideoClipElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAPlaylistElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PLAYLIST_ITEM *gsa_playlist, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_PLAYLIST_ITEM *nav_playlist = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAPlaylistElement Result------>"));
#endif

    nav_playlist = &(nav_obj->generic_object.playlist_item);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_playlist->result_name.string.system_string,
        nav_playlist->item.object.title, NAV_MAX_STR_LEN);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_playlist->synopsis.string.system_string,
        nav_playlist->description, NAV_MAX_STR_LEN);

    /* Core wil be passing only one element in the array, hence retrieving zero th element  */
    if ((gsa_playlist->nb_genres > 0) && (gsa_playlist->pGenres != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_playlist->pGenres[0].string.system_string,
            nav_playlist->genre, NAV_MAX_STR_LEN);
    }

    if ((gsa_playlist->nb_artists > 0) && (gsa_playlist->pArtists != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_playlist->pArtists[0].string.system_string,
            nav_playlist->artist, NAV_MAX_STR_LEN);
    }

    status = GetServerInfoFromDLNALocator(&(gsa_playlist->locator), nav_obj->udn,
                nav_playlist->item.object.id);

    CopyParambagInfoToNavItem(gsa_playlist->extended_info, &(nav_playlist->item));

    GSUTIL_GetParameterFromParambag(gsa_playlist->extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA, &handle, 0);
    ENGAPICmcUtilGetCByteArrayFromSystemString(handle, nav_playlist->time, NAV_MAX_STR_LEN);

    ENGAPIAppBaseConvertMJDToYYMMDDString(gsa_playlist->date, nav_playlist->date);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("title: [%s]", nav_playlist->item.object.title));
    EPGE_DBG(("description: [%s]", nav_playlist->description));
    EPGE_DBG(("genre: [%s]", nav_playlist->genre));
    EPGE_DBG(("artist: [%s]", nav_playlist->artist));
    EPGE_DBG(("date: [%s]", nav_playlist->date));
    EPGE_DBG(("time: [%s]", nav_playlist->time));
#endif

    EPGE_DBG(("CopyDLNAPlaylistElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNATextElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_TEXT_ITEM *gsa_text, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
    NAV_UPNP_CDS_TEXT_ITEM *nav_text = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNATextElement Result------>"));
#endif

    nav_text = &(nav_obj->generic_object.text_item);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_text->result_name.string.system_string,
        nav_text->item.object.title, NAV_MAX_URI_LEN);
    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_text->synopsis.string.system_string,
        nav_text->description, NAV_MAX_URI_LEN);

    /* Core wil be passing only one element in the array, hence retrieving zero th element  */
    if ((gsa_text->nb_authors > 0) && (gsa_text->pAuthor != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_text->pAuthor[0].string.system_string,
            nav_text->author, NAV_MAX_URI_LEN);
    }

    CopyParambagInfoToNavItem(gsa_text->extended_info, &(nav_text->item));

    status = GetServerInfoFromDLNALocator(&(gsa_text->locator), nav_obj->udn,
                    nav_text->item.object.id);

    GSUTIL_GetParameterFromParambag(gsa_text->extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA,
        &handle, 0);
    ENGAPICmcUtilGetCByteArrayFromSystemString(handle,
        nav_text->time, NAV_MAX_STR_LEN);

    ENGAPIAppBaseConvertMJDToYYMMDDString(gsa_text->date, nav_text->date);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("date: [%s]", nav_text->date));
    EPGE_DBG(("time: [%s]", nav_text->time));
    EPGE_DBG(("author: [%s]", nav_text->author));
    EPGE_DBG(("description: [%s]", nav_text->description));
    EPGE_DBG(("title: [%s]", nav_text->item.object.title));
#endif
    EPGE_DBG(("CopyDLNATextElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAContainerElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_CONTAINER *gsa_container, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_CONTAINER *nav_container = NULL;
    SYSTEMSTRING_Handle string_hndl = SYSTEMSTRING_NULL_HANDLE;
    GSA_LOCATOR loc = {0};

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNAContainerElement Result-------->"));
#endif

    nav_container = &(nav_obj->generic_object.container);

    status = GetServerInfoFromDLNALocator(&(gsa_container->locator), nav_obj->udn,
        nav_container->object.id);

    nav_container->child_count = gsa_container->child_count;
    nav_container->searchable = (gsa_container->searchable > 0 ? NAV_TRUE:NAV_FALSE);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_container->result_name.string.system_string,
        nav_container->object.title, NAV_MAX_URI_LEN);

    GSUTIL_GetParameterFromParambag(gsa_container->extended_info,
            GSA_RESULT_PARAM_TYPE_ICON_URL, GSA_SEARCH_SOURCE_DLNA,
            &loc, sizeof(GSA_LOCATOR));
    GSUTIL_GetCByteArrayFromSysLocator(&loc, NAV_MAX_STR_LEN,
            SYSTEMLOCATOR_PROPID_S_URI, nav_container->object.icon);

    GSUTIL_GetParameterFromParambag(gsa_container->extended_info,
            GSA_RESULT_PARAM_TYPE_DLNA_PARENT_ID,
            GSA_SEARCH_SOURCE_DLNA, &string_hndl, 0);
    ENGAPICmcUtilGetCByteArrayFromSystemString(string_hndl,
            nav_container->object.parent_id, NAV_MAX_STR_LEN);

    GSUTIL_GetParameterFromParambag(gsa_container->extended_info,
            GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT, GSA_SEARCH_SOURCE_DLNA,
            &(nav_container->object.rating), 0);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("title: [%s]", nav_container->object.title));
    EPGE_DBG(("child_count: [%u]", nav_container->child_count));
    EPGE_DBG(("searchable: [%u]", nav_container->searchable));
    EPGE_DBG(("icon: [%s]", nav_container->object.icon));
    EPGE_DBG(("parent_id: [%s]", nav_container->object.parent_id));
    EPGE_DBG(("rating: [%d]", nav_container->object.rating));
#endif
    EPGE_DBG(("CopyDLNAContainerElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAMusicArtistElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_ARTIST *gsa_music_artist, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_MUSIC_ARTIST *nav_music_artist = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNAMusicArtistElement Result-------->"));
#endif

    nav_music_artist = &(nav_obj->generic_object.music_artist);

    GSUTIL_GetCByteArrayFromSysLocator(&(gsa_music_artist->artist_discography_URI),
        NAV_MAX_STR_LEN, SYSTEMLOCATOR_PROPID_S_URI,
        nav_music_artist->artist_discography_uri);

    status = CopyDLNAContainerElement(&(gsa_music_artist->container_prop), nav_obj);

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("artist_discography_uri: [%s]", nav_music_artist->artist_discography_uri));
#endif

    EPGE_DBG(("CopyDLNAMusicArtistElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAPlaylistContainerElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PLAYLIST_CONTAINER *gsa_playlist_container,
    _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_PLAYLIST_CONTAINER *nav_playlist_container = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNAPlaylistContainerElement Result-------->"));
#endif

    nav_playlist_container= &(nav_obj->generic_object.playlist_container);

    status = CopyDLNAContainerElement(&(gsa_playlist_container->container_prop),
                nav_obj);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_playlist_container->synopsis.string.system_string,
            nav_playlist_container->description, NAV_MAX_STR_LEN);

    /* Core wil be passing only one element in the array, hence retrieving zero th element  */
    if ((gsa_playlist_container->nb_artists > 0) &&
        (gsa_playlist_container->pArtists != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_playlist_container->pArtists[0].string.system_string,
            nav_playlist_container->artist, NAV_MAX_URI_LEN);
    }

    ENGAPIAppBaseConvertMJDToYYMMDDString(gsa_playlist_container->date, nav_playlist_container->date);

    GSUTIL_GetParameterFromParambag(gsa_playlist_container->container_prop.extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA, &handle, 0);

    ENGAPICmcUtilGetCByteArrayFromSystemString(handle,
        nav_playlist_container->time, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("description: [%s]", nav_playlist_container->description));
    EPGE_DBG(("date: [%s]", nav_playlist_container->date));
    EPGE_DBG(("artists: [%s]", nav_playlist_container->artist));
    EPGE_DBG(("time: [%s]", nav_playlist_container->time));
#endif
    EPGE_DBG(("CopyDLNAPlaylistContainerElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAAlbumElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_ALBUM *gsa_album, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_ALBUM    *nav_album = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNAAlbumElement Result-------->"));
#endif

    nav_album = &(nav_obj->generic_object.album);

    ENGAPIAppBaseConvertMJDToYYMMDDString(gsa_album->date, nav_album->date);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_album->synopsis.string.system_string,
        nav_album->description, NAV_MAX_STR_LEN);

    GSUTIL_GetParameterFromParambag(gsa_album->container_prop.extended_info,
         GSA_RESULT_PARAM_TYPE_DLNA_TIME, GSA_SEARCH_SOURCE_DLNA, &handle, 0);

    ENGAPICmcUtilGetCByteArrayFromSystemString(handle,
        nav_album->time, NAV_MAX_STR_LEN);

    status = CopyDLNAContainerElement(&(gsa_album->container_prop), nav_obj);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("date: [%s]", nav_album->date));
    EPGE_DBG(("time: [%s]", nav_album->time));
    EPGE_DBG(("description: [%s]", nav_album->description));
#endif
    EPGE_DBG(("CopyDLNAAlbumElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAMusicAlbumElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_ALBUM *gsa_music_album, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_MUSIC_ALBUM *nav_music_album = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAMusicAlbumElement Result-------->"));
#endif

    nav_music_album = &(nav_obj->generic_object.music_album);

    status = CopyDLNAAlbumElement(&(gsa_music_album->album_prop), nav_obj);

    /* Core wil be passing only one element in the array, hence retrieving zero th element  */
    if ((gsa_music_album->nb_artists > 0) && (gsa_music_album->pArtists != NULL))
    {
        ENGAPICmcUtilGetCByteArrayFromSystemString(
            (SYSTEMSTRING_Handle)gsa_music_album->pArtists[0].string.system_string,
            nav_music_album->artist, NAV_MAX_STR_LEN);
    }

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("artist: [%s]", nav_music_album->artist));
#endif

    EPGE_DBG(("CopyDLNAMusicAlbumElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAPhotoAlbumElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_PHOTO_ALBUM *gsa_photo_album, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("CopyDLNAPhotoAlbumElement Result------>"));
#endif

    status = CopyDLNAAlbumElement(&(gsa_photo_album->album_prop), nav_obj);

    EPGE_DBG(("CopyDLNAPhotoAlbumElement Result End status: %d", status));

return status;
}

static GS_STATUS CopyDLNAStorageFolderElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_STORAGE_FOLDER *gsa_storage_folder,
    _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_STORAGE_FOLDER *nav_storage_folder = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAStorageFolderElement Result-------->"));
#endif

    nav_storage_folder = &(nav_obj->generic_object.storage_folder);

    status = CopyDLNAContainerElement(&(gsa_storage_folder->container_prop), nav_obj);

    (void)sprintf((char *)nav_storage_folder->storage_used,
                       "%d", gsa_storage_folder->storage_used);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("storage_used: [%s]", nav_storage_folder->storage_used));
#endif
    EPGE_DBG(("CopyDLNAStorageFolderElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAGenreElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_GENRE *gsa_genre, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_GENRE *nav_genre = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAGenreElement Result-------->"));
#endif

    nav_genre = &(nav_obj->generic_object.genre);

    status = CopyDLNAContainerElement(&(gsa_genre->container_prop), nav_obj);

    ENGAPICmcUtilGetCByteArrayFromSystemString((SYSTEMSTRING_Handle)gsa_genre->description.string.system_string,
        nav_genre->description, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
        EPGE_DBG(("storage_used: [%s]", nav_genre->description));
#endif

    EPGE_DBG(("CopyDLNAGenreElement Result End status: %d", status));

    return status;
}

static GS_STATUS  CopyDLNAMusicGenreElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MUSIC_GENRE *gsa_music_genre, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAMusicGenreElement Result-------->"));
#endif

    status = CopyDLNAGenreElement(&(gsa_music_genre->genre_prop), nav_obj);

    EPGE_DBG(("CopyDLNAMusicGenreElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAMovieGenreElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_MOVIE_GENRE *gsa_movie_genre, _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAMovieGenreElement Result-------->"));
#endif

    status = CopyDLNAGenreElement(&(gsa_movie_genre->genre_prop), nav_obj);

    EPGE_DBG(("CopyDLNAMovieGenreElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAStorageVolumeElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_STORAGE_VOLUME *gsa_storage_volume,
    _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_STORAGE_VOLUME *nav_storage_vol = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAStorageVolumeElement Result-------->"));
#endif

    nav_storage_vol = &(nav_obj->generic_object.storage_volume);

    status = CopyDLNAContainerElement(&(gsa_storage_volume->container_prop), nav_obj);

    (void)sprintf((char *)nav_storage_vol->storage_free,
                       "%d", gsa_storage_volume->storageFree);
    (void)sprintf((char *)nav_storage_vol->storage_total,
                       "%d", gsa_storage_volume->storageTotal);
    (void)sprintf((char *)nav_storage_vol->storage_used,
                       "%d", gsa_storage_volume->storageUsed);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_storage_volume->stroageMedium.string.system_string,
            nav_storage_vol->storage_medium, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("storage_free: [%s]", nav_storage_vol->storage_free));
    EPGE_DBG(("storage_total: [%s]", nav_storage_vol->storage_total));
    EPGE_DBG(("storage_used: [%s]", nav_storage_vol->storage_used));
    EPGE_DBG(("storage_used: [%s]", nav_storage_vol->storage_medium));
#endif
    EPGE_DBG(("CopyDLNAStorageVolumeElement Result End status: %d", status));

    return status;
}

static GS_STATUS CopyDLNAStorageSystemElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_STORAGE_SYSTEM *gsa_storage_system,
    _out_ NAV_OBJECT *nav_obj)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    NAV_UPNP_CDS_STORAGE_SYSTEM *nav_storage_sys = NULL;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("CopyDLNAStorageSystemElement Result-------->"));
#endif

    nav_storage_sys = &(nav_obj->generic_object.storage_system);

    status = CopyDLNAContainerElement(&(gsa_storage_system->container_prop), nav_obj);

    (void)sprintf((char *)nav_storage_sys->storage_free,
                       "%d", gsa_storage_system->storageFree);
    (void)sprintf((char *)nav_storage_sys->storage_total,
                       "%d", gsa_storage_system->storageTotal);
    (void)sprintf((char *)nav_storage_sys->storage_used,
                       "%d", gsa_storage_system->storageUsed);

    ENGAPICmcUtilGetCByteArrayFromSystemString(
        (SYSTEMSTRING_Handle)gsa_storage_system->stroageMedium.string.system_string,
         nav_storage_sys->storage_medium, NAV_MAX_STR_LEN);

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("storage_used: [%s]", nav_storage_sys->storage_used));
    EPGE_DBG(("storageTotal: [%s]", nav_storage_sys->storage_total));
    EPGE_DBG(("storageFree: [%s]", nav_storage_sys->storage_free));
    EPGE_DBG(("storage_medium: [%s]", nav_storage_sys->storage_medium));
#endif
   EPGE_DBG(("CopyDLNAStorageSystemElement Result End status: %d", status));

   return status;
}

static void CopyDLNASearchResultElement(
    _in_ GSA_RESULT_ELEMENT_DLNA_ASSET *result_elem, _out_ NAV_OBJECT *result)
{

    EPGE_DBG(("CopyDLNASearchResultElement: asset type :%d", result_elem->asset_type));

    switch(result_elem->asset_type)
    {
        case GS_DLNA_RESULT_ITEM_TYPE_AUDIO:
            CopyDLNAAudioElement(&(result_elem->dlna.audio_asset),
                result);
            result->type = CDS_AUDIO_ITEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_IMAGE:
            CopyDLNAImageElement(&(result_elem->dlna.image_asset),
                result);
            result->type = CDS_IMAGE_ITEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_VIDEO:
            CopyDLNAVideoElement(&(result_elem->dlna.video_asset),
                result);
            result->type = CDS_VIDEO_ITEM;
            break;
        case GS_DLNA_RESULT_ITEM_TYPE_AUDIO_EXT:
            CopyDLNAAudioExtElement(&(result_elem->dlna.audio_asset_ext),
                result);
            result->type = CDS_AUDIO_ITEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_MUSIC_TRACK:
            CopyDLNAMusicTrackElement(&(result_elem->dlna.aud_music_track),
                result);
            result->type = CDS_MUSIC_TRACK;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_AUDIO_BROADCAST:
            CopyDLNAAudioBroadcastElement(&(result_elem->dlna.aud_broadcast),
                result);
            result->type = CDS_AUDIO_BROADCAST;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_AUDIO_BOOK:
            CopyDLNAAudioBookElement(&(result_elem->dlna.aud_book),
                result);
            result->type = CDS_AUDIO_BOOK;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_IMAGE_EXT:
            CopyDLNAImageExtElement(&(result_elem->dlna.image_asset_ext),
                result);
            result->type = CDS_IMAGE_ITEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_PHOTO:
            CopyDLNAPhotoElement(&(result_elem->dlna.photo),
                result);
            result->type = CDS_PHOTO;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_PERSON:
            CopyDLNAPersonElement(&(result_elem->dlna.person),
                result);
            result->type = CDS_PERSON;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_VIDEO_EXT:
            CopyDLNAVideoExtElement(&(result_elem->dlna.video_asset_ext),
                result);
            result->type = CDS_VIDEO_ITEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_MOVIE:
            CopyDLNAMovieElement(&(result_elem->dlna.vid_movie),
                result);
            result->type = CDS_MOVIE;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_VIDEO_BROADCAST:
            CopyDLNAVideoBroadcastElement(&(result_elem->dlna.vid_video_broadcast),
                result);
            result->type = CDS_VIDEO_BROADCAST;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_MUSIC_VIDEO_CLIP:
            CopyDLNAMusicVideoClipElement(&(result_elem->dlna.vid_music_video_clip),
                result);
            result->type = CDS_MUSIC_VIDEOCLIP;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_PLAYLIST_ITEM:
            CopyDLNAPlaylistElement(&(result_elem->dlna.itm_playlist_item),
                result);
            result->type = CDS_PLAYLIST_ITEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_TEXT_ITEM:
            CopyDLNATextElement(&(result_elem->dlna.itm_text_item),
                result);
            result->type = CDS_TEXT_ITEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_CONTAINER:
            CopyDLNAContainerElement(&(result_elem->dlna.container),
                result);
            result->type = CDS_CONTAINER;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_MUSIC_ARTIST:
            CopyDLNAMusicArtistElement(&(result_elem->dlna.person_music_artist),
                result);
            result->type = CDS_MUSIC_ARTIST;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_PLAYLIST_CONTAINER:
            CopyDLNAPlaylistContainerElement(
                &(result_elem->dlna.cont_playlist_container), result);
            result->type = CDS_PLAYLIST_CONTAINER;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_ALBUM:
            CopyDLNAAlbumElement(&(result_elem->dlna.cont_album),
                result);
            result->type = CDS_ALBUM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_MUSIC_ALBUM:
            CopyDLNAMusicAlbumElement(&(result_elem->dlna.alb_music_album),
                result);
            result->type = CDS_MUSIC_ALBUM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_PHOTO_ALBUM:
            CopyDLNAPhotoAlbumElement(&(result_elem->dlna.alb_photo_album),
                result);
            result->type = CDS_PHOTO_ALBUM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_MUSIC_GENRE:
            CopyDLNAMusicGenreElement(&(result_elem->dlna.cont_music_genre),
                result);
            result->type = CDS_MUSIC_GENRE;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_MOVIE_GENRE:
            CopyDLNAMovieGenreElement(&(result_elem->dlna.cont_movie_genre),
                result);
            result->type = CDS_MOVIE_GENRE;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_GENRE:
            CopyDLNAGenreElement(&(result_elem->dlna.cont_genre),
                result);
            result->type = CDS_GENRE;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_STORAGE_VOLUME:
            CopyDLNAStorageVolumeElement(&(result_elem->dlna.cont_storage_vol),
                result);
            result->type = CDS_STORAGE_VOLUME;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_STORAGE_SYSTEM:
            CopyDLNAStorageSystemElement(&(result_elem->dlna.cont_storage_system),
                result);
            result->type = CDS_STORAGE_SYSTEM;
            break;

        case GS_DLNA_RESULT_ITEM_TYPE_STORAGE_FOLDER:
            CopyDLNAStorageFolderElement(&(result_elem->dlna.cont_storage_folder),
                result);
            result->type = CDS_STORAGE_FOLDER;
            break;

        default:
            result->type = CDS_DUMMY;
            EPGE_ERROR_DBG(("SerialiseHNDObject: unknown DLNA type "));
            break;
    }

}

static GS_STATUS GetServerInfoFromDLNALocator(_in_ GSA_LOCATOR *locator,
    _out_ UBYTE *udn, _out_ UBYTE *object_id)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    STATUS status = ERROR;
    GSA_DLNA_OBJECT_LOCATOR *dlna_loc = NULL;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    if ((locator->type == GSA_LOCATOR_TYPE_DLNA_OBJECT) && (object_id != NULL)
        && (udn != NULL))
    {
        if ((sizeof(GSA_DLNA_OBJECT_LOCATOR) ==
            locator->locator.aggr_id.data_len) &&
            (locator->locator.aggr_id.pData != NULL))
        {
            dlna_loc = locator->locator.aggr_id.pData;

            handle = (SYSTEMSTRING_Handle)dlna_loc->object_id.string.system_string;

            status = ENGAPICmcUtilGetCByteArrayFromSystemString(
                                        handle, object_id, NAV_MAX_STR_LEN);

            handle = (SYSTEMSTRING_Handle)dlna_loc->server_udn.string.system_string;

            status |= ENGAPICmcUtilGetCByteArrayFromSystemString(
                                        handle, udn, NAV_MAX_STR_LEN);
            if (status == OK)
            {
                gs_status = GS_STATUS_OK;
                EPGE_DBG(("GetServerInfoFromDLNALocator: udn:[%s]", udn));
                EPGE_DBG(("GetServerInfoFromDLNALocator: object_id:[%s]", object_id));
            }
        }
    }

    EPGE_DBG(("GetServerInfoFromDLNALocator: gsa_status:[%d]", gs_status));

    return gs_status;
}
#endif /* FEATURE_MEDIA_EXTENDER */

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static void CopyPurchaseHistorySearchResultElement(_in_ GSA_RESULT_ELEMENT_PURCHASE_HISTORY *gsa_result_elem,
    _out_ PURCHASE_HISTORY_RESULT_ELEM *result)
{
    if (gsa_result_elem->price.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->price = (SYSTEMSTRING_Handle)gsa_result_elem->price.string.system_string;
    }
    if (gsa_result_elem->content_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->content_name = (SYSTEMSTRING_Handle)gsa_result_elem->content_name.string.system_string;
    }
    else
    {
        EPGE_ERROR_DBG(("CopyPurchaseHistorySearchResultElement: Unknown string type."));
    }

    result->purchase_date = gsa_result_elem->purchase_date;
    result->expiry_date = gsa_result_elem->expiry_date;

#ifdef GLOBAL_SEARCH_DEBUG
    EPGE_DBG(("Purchase History RESULTS-------->"));
    EPGE_DBG(("Price: [%x]", result->price));
    EPGE_DBG(("Content Name: [%x]", result->content_name));
    EPGE_DBG(("Purchase Date: [%u]", result->purchase_date));
    EPGE_DBG(("Expiry Date: [%u]", result->expiry_date));
#endif

}
#endif /*FEATURE_GSA_PURCHASE_HISTORY*/

#endif /* FEATURE_GLOBAL_SEARCH */
