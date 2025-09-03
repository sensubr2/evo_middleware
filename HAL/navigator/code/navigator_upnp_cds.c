/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           : navigator_browse_mgr.c
 *  Author              : T. Keerthi Kumar
 *  Originated          :
 *
 *  Description         : This contains the Browse manager implementations of
 *                      : the Navigator module.
 *                      :
 *                      : CQ886958: Mediashare Phase2 Implementation
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*#include "ucos.h"*/
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_browse_mgr.h"
#include "navigator_search_mgr.h"
#include "navigator_upnp_cds.h"
#include "navigator_utils.h"
#include "navigator_upnp.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726 */


#define NAV_OPEN_BRACKET_STR    "("
#define NAV_CLOSE_BRACKET_STR   ")"

#define NAV_INCREMENT_BY_STRLEN(X)  ((X) + NAV_STRLEN((char*)(X)))

#define NAV_SEARCH_CRITERIA_CLASS_STR       "upnp:class derivedfrom "

#define NAV_SEARCH_CRITERIA_SEPERATOR_STR   " or "

#define NAV_SEARCH_CRITERIA_PARENT_ID_STR   " and @parentID = "

#define NAV_SORT_ORDER_TEXT_STR             " and dc:title <= "

/************************* Internal Data Structures ****************************/

typedef struct playlist_response_hdlr
{
    NAV_BROWSE_UPNP_CALLBACK_PARAM * p_callback_param;
    NAV_BROWSEMGR_PLAYLIST_PARAM  * p_cookie;
}NAV_PLAYLIST_RESP_HDLR;

typedef struct parse_playlist_response
{
    NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr;
    NAV_USHORT total_matches;
}NAV_PLAYLIST_PARSE_RESP_HDLR;

typedef struct _xml_search_param
{
    SEARCH_PARAMS search_params;
    NAV_UBYTE start_index_str[NAV_MAX_USHORT_TO_STR_LEN];
    NAV_UBYTE request_count_str[NAV_MAX_USHORT_TO_STR_LEN];
}NAV_SEARCH_XML_PARAM_HDLR;

typedef struct _search_request_hdlr
{
    NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr;
    NAV_SEARCH_XML_PARAM_HDLR xml_src_param;
    SYSTEMUTIL_XML_Document_t * p_action_doc;
    NAV_UBYTE * p_action_name;
}NAV_SEARCH_REQ_HDLR;

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_AppendAssetType(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FrameSortCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FrameFilterCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FillSearchCriteriaParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FillSortCriteriaParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FillFilterCriteriaParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FillSearchConfigParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr);

NAV_API_STATUS NAV_SEARCHMGR_SetContainerID(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SetSearchCriteria(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SetFilterCriteria(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SetStartingIndex(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SetRequestCount(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SetSortCriteria(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_SearchRequestSanity(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FillSearchRequestParam(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FillCriteriaStringParam(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchRequestParam(NAV_SEARCH_REQ_HDLR *p_hdlr);

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchRequestXML(NAV_SEARCH_REQ_HDLR *p_hdlr);

typedef NAV_API_STATUS (*CriteriaStrConstructors)(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr);

typedef NAV_API_STATUS (*FrameSearchRequestParamHdlr)(NAV_SEARCH_REQ_HDLR *p_hdlr);

typedef NAV_API_STATUS (*CreateSearchRequestHdlrs)(NAV_SEARCH_REQ_HDLR *p_action_hdlr);

typedef NAV_API_STATUS (*FillSearchRequestParamHdlr)(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr);

static CriteriaStrConstructors NAV_FP_CriteriaStrConstructors[] =
                                                            {
                                                                NAV_SEARCHMGR_FrameSearchCriteria,
                                                                NAV_SEARCHMGR_AppendAssetType,
                                                                NAV_SEARCHMGR_FrameSortCriteria,
                                                                NAV_SEARCHMGR_FrameFilterCriteria,
                                                                NULL
                                                            };

static FrameSearchRequestParamHdlr NAV_FP_FrameSearchRequestParamHdlr[] =
                                                            {
                                                                NAV_SEARCHMGR_SetContainerID,
                                                                NAV_SEARCHMGR_SetSearchCriteria,
                                                                NAV_SEARCHMGR_SetFilterCriteria,
                                                                NAV_SEARCHMGR_SetStartingIndex,
                                                                NAV_SEARCHMGR_SetRequestCount,
                                                                NAV_SEARCHMGR_SetSortCriteria,
                                                                NULL
                                                            };

static FillSearchRequestParamHdlr NAV_FP_FillSearchRequestParamHdlr[] =
                                                            {
                                                                NAV_SEARCHMGR_FillSearchCriteriaParam,
                                                                NAV_SEARCHMGR_FillSortCriteriaParam,
                                                                NAV_SEARCHMGR_FillFilterCriteriaParam,
                                                                NAV_SEARCHMGR_FillSearchConfigParam,
                                                                NULL
                                                            };


static CreateSearchRequestHdlrs NAV_FP_CreateSearchRequestHdlrs[] =
                                                            {
                                                                NAV_SEARCHMGR_SearchRequestSanity,
                                                                NAV_SEARCHMGR_FillSearchRequestParam,
                                                                NAV_SEARCHMGR_FillCriteriaStringParam,
                                                                NAV_SEARCHMGR_FrameSearchRequestParam,
                                                                NAV_SEARCHMGR_FrameSearchRequestXML,
                                                                NULL
                                                            };

/************************* Internal Function Prototypes ****************************/

typedef NAV_API_STATUS (*PlaylistResponseHdlr) (NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr);

typedef void (*ParsePlaylistResponseHdlr ) (NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr);

typedef void (*PlaylistMetaDataUpdateHdlr)(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr);

static NAV_API_STATUS NAV_PLAYLIST_DecodeResponseHandle(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr);

static NAV_API_STATUS NAV_PLAYLIST_ProcessResponseStatus(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr);

static NAV_API_STATUS NAV_PLAYLIST_ProcessResponseData(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr);

static NAV_API_STATUS NAV_PLAYLIST_DestroyResponseParam(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr);

static void NAV_PLAYLIST_UpdPlaylistTotalStatus(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr);

static void NAV_PLAYLIST_UpdPlaylistIndexStatus(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr);

static void NAV_PLAYLIST_FetchMetaData(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr);

static void NAV_PLAYLIST_UpdateMetaData(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr);

void NAV_SOAP_ParseRequested_Metadata(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr, const char *req_metadata);

/************************* Internal Function Pointer Handlers ****************************/

static PlaylistMetaDataUpdateHdlr NAV_FP_PlaylistMetaDataUpdateHdlr[] =
                                                        {
                                                            NAV_PLAYLIST_UpdPlaylistTotalStatus,
                                                            NAV_PLAYLIST_UpdPlaylistIndexStatus,
                                                            NULL
                                                        };

static ParsePlaylistResponseHdlr NAV_FP_ParsePlaylistResponseHdlr[] =
                                                        {
                                                            NAV_PLAYLIST_FetchMetaData,
                                                            NAV_PLAYLIST_UpdateMetaData,
                                                            NULL
                                                        };
static PlaylistResponseHdlr NAV_FP_PlaylistResponseHdlr[] =
                                                        {
                                                            NAV_PLAYLIST_DecodeResponseHandle,
                                                            NAV_PLAYLIST_ProcessResponseStatus,
                                                            NAV_PLAYLIST_ProcessResponseData,
                                                            NAV_PLAYLIST_DestroyResponseParam,
                                                            NULL
                                                        };

FILTER_TYPE_STRING l_filter_type[] =
{
    {NAV_FILTER_ALL,                    "*"},
    {NAV_FILTER_TITLE,                  "dc:title"},
    {NAV_FILTER_DATE,                   "dc:date"},
    {NAV_FILTER_OBJECT_ID,              "@id"},
    {NAV_FILTER_PARENT_ID,              "@parentID"},
    {NAV_FILTER_CHANNEL_ID,             "upnp:channelID"},
    {NAV_FILTER_SERIES_ID,              "upnp:seriesID"},
    {NAV_FILTER_RATING,                 "upnp:rating"},
    {NAV_FILTER_RECORD_START_DATETIME,  "upnp:recordedStartDateTime"},
    {NAV_FILTER_DURATION,               "res@duration"},
    {NAV_FILTER_RECORD_DURATION,        "upnp:recordedDuration"},
    {NAV_FILTER_THUMBNAIL_URL,          "upnp:icon"},
    {NAV_FILTER_PDL_ASSET_ID,           "vx:X_assetID"},
    {NAV_FILTER_PDL_CATALOG_ID,         " "},
    {NAV_FILTER_PDL_GROUP_ID,           "vx:X_groupID"},
    {NAV_FILTER_PDL_CONTENT_TYPE,       "vx:X_PDLContentType"},
    {NAV_FILTER_RES,                    "res"},
    {NAV_FILTER_GENRE,                  "vx:X_genre"},
    {NAV_FILTER_SUB_GENRE,               "vx:X_genre@extended"},
    {NAV_FILTER_HD_FLAG,                 "vx:X_flags@hd"},
    {NAV_FILTER_SD_FLAG,                 "vx:X_flags@sd"},
    {NAV_FILTER_3D_FLAG,                 "vx:X_flags@3d"},
    {NAV_FILTER_LINKED_FLAG,             "vx:X_flags@isLinked"},
    {NAV_FILTER_IPPV_FLAG,               "vx:X_flags@ippv"},
    {NAV_FILTER_OPPV_FLAG,               "vx:X_flags@oppv"},
    {NAV_FILTER_REC_STATUS,              "vx:X_recStatus"},
    {NAV_FILTER_CONTENT_STATUS,          "vx:X_recStatus@contentStatus"},
    {NAV_FILTER_IS_FAILED,               "vx:X_recStatus@failed"},
    {NAV_FILTER_RESTRICTED,              "@restricted"},
    {NAV_FILTER_CLASS,                   "upnp:class "},
    {NAV_FILTER_CHILD_COUNT,             "@childCount"},
    {NAV_FILTER_SEARCHABLE,              "@searchable"},
    {NAV_FILTER_DESCRIPTION,             "dc:description"},
    {NAV_FILTER_LONG_DESCRIPTION,        "upnp:longdescription"},
    {NAV_FILTER_PROGRAM_ID,              "upnp:programID"},
    {NAV_FILTER_CHANNEL_NR,              "upnp:channelNr"},
    {NAV_FILTER_CHANNEL_NAME,            "upnp:channelName"},
    {NAV_FILTER_SCHD_START_TIME,         "upnp:scheduledStartTime"},
    {NAV_FILTER_SCHD_END_TIME,           "upnp:scheduledEndTime"},
    {NAV_FILTER_SCHD_DURATION,           "upnp:scheduledDuration"},
    {NAV_FILTER_SRS_REC_SCHD_ID,         "upnp:srsRecordScheduleID"},
    {NAV_FILTER_SRS_REC_TASK_ID,         "upnp:srsRecordTaskID"},
    {NAV_FILTER_LAST_PLAYBACK_POS,       "vx:X_lastPlaybackPosition"},
    {NAV_FILTER_SERVICE_TYPE,            "vx:X_serviceType"},
    {NAV_FILTER_PARENT_SERV_LOCATOR,     "vx:X_parentServiceLocator"},
    {NAV_FILTER_BASE_TYPE,               "vx:X_baseType"},
    {NAV_FILTER_BOOKING_TIME,            "vx:X_bookingTime"},
    {NAV_FILTER_BOOKING_TYPE,            "vx:X_bookingType"},
    {NAV_FILTER_BOOKING_DISK_QUOTA_NAME, "vx:X_bookingDiskQuotaName"},
    {NAV_FILTER_BOOKING_ACTIVE,          "vx:X_bookingActive"},
    {NAV_FILTER_BOOKING_KEEP,            "vx:X_bookingKeep"},
    {NAV_FILTER_BOOKING_LOCK,            "vx:X_bookingLock"},
    {NAV_FILTER_EXTENSION_START_DURATION,"vx:X_extensionStartDur"},
    {NAV_FILTER_REC_EXCEPTION,           "vx:X_recStatus@exception"},
    {NAV_FILTER_REC_STATE,               "vx:X_recStatus@recState"},
    {NAV_FILTER_REMINDER_STATUS,          "vx:X_reminderStatus"},
    {NAV_FILTER_BOOKING_SOURCE,           "vx:X_bookingSource"},
    {NAV_FILTER_CANONICAL_NAME,           "vx:X_canonicalName"},
    {NAV_FILTER_IS_SERIES_LINKED,         "vx:X_isSeriesLinked"},
    {NAV_FILTER_IS_VIEWED,                "vx:X_isViewed"},
    {NAV_FILTER_PDL_DOWNLOAD_STATUS,      "vx:X_pdlDownloadStatus"},
    {NAV_FILTER_PDL_PLAYBACK_AVAILABLE,   "vx:X_pdlPlaybackAvailable"},
    {NAV_FILTER_PUSH_LOCATOR,             "vx:X_pushLocator"},
    {NAV_FILTER_REC_SHAREABLE,            "vx:X_systemShareable"},
    {NAV_FILTER_CONTENT_FLAGS,            "vx:X_ContentFlags"},
    {NAV_FILTER_FINAL_EXPIRY_DATE,        "vx:X_FinalExpiryDate"},
    {NAV_FILTER_FECM_ID,                  "vx:X_FECMID"},
    {NAV_FILTER_PURCHASE_PACKET,          "vx:X_PurchasePacket"},
    {NAV_FILTER_PURCHASE_PACKET_VALID,    "vx:X_PurchasePacket@Valid"},
    {NAV_FILTER_BOOKING_TIME_OFFSET,      "vx:X_bookingTimeOffset"},
    {NAV_FILTER_IS_PLAYING,               "vx:X_isPlaying"},
    {NAV_FILTER_RES_SIZE,                 "res@size"},
    {NAV_FILTER_AUDIO_TYPE,               "vx:X_audioType"},
    {NAV_FILTER_DISK_ESTIMATED_SIZE,      "vx:X_DiskEstimatedSize"},
    {NAV_FILTER_PAY_PERVIEW,              "upnp:payPerView"},
    {NAV_FILTER_CONTENT_URI,              "vx:X_ContentSourceURL"},
    {NAV_FILTER_IS_FULLY_VIEWED,          "vx:X_isFullyViewed"},
    {NAV_FILTER_SIGNUP_CRID_INFO,         "vx:X_UCRID"},
    {NAV_FILTER_OPPV_OPCODE,              "vx:X_OPPVCode"},
    {NAV_FILTER_OPCODEDOWNLOAD_EXCEPTION_CODE,  ""},
    {NAV_FILTER_IPVOD_EXPIRY_TIME, "vx:X_IPVODExpiryTime"},
    {NAV_FILTER_MED, "vx:X_MED"},
    {NAV_FILTER_SERIES_TITLE, "upnp:seriesTitle"},
    {NAV_FILTER_EPG_INFO_BITS, "vx:X_EpgInfoBits"},
    {NAV_FILTER_SIGNUP_ID, "vx:X_SignupID"},
    {NAV_FILTER_IS_COLLAPSED, "vx:X_isCollapsed"},
    {NAV_FILTER_DOWNLOAD_ENDTIME, "vx:X_pdlDownloadCompletionTime"},
    {NAV_FILTER_BOOKING_SAVE, "vx:X_SignupBookingSave"},
    {NAV_FILTER_GROUP_TYPE,   "vx:X_groupType"}, /*ULive01505195*/
    {NAV_FILTER_EXPIRATION_TIME, "vx:X_expirationTime"}, /*ULive01505195*/
    {NAV_FILTER_HEP_PURCHASED, "vx:X_flags@hep_purchased"},
    {NAV_FILTER_REPORTED_VIEWED, "vx:X_reportedViewed"},
    {NAV_FILTER_OFFER_ID, "vx:X_offerId"},
    {NAV_FILTER_XTV_PHY_ASSET_ID,         "vx:X_XtvPhyAssetId"}
};


/* Data structure for mapping event types to corresponding event handlers */
static OBJECT_STRING l_object_type[] =
{
    {CDS_DUMMY,             "\0"},
    {CDS_ITEM,              UPNP_ITEM},
    {CDS_AUDIO_ITEM,        UPNP_ITEM_AUDIO},
    {CDS_MUSIC_TRACK,       UPNP_ITEM_AUDIOITEM_MUSICTRACK},
    {CDS_AUDIO_BROADCAST,   UPNP_ITEM_AUDIOITEM_AUDIOBROADCAST},
    {CDS_AUDIO_BOOK,        UPNP_ITEM_AUDIOITEM_AUDIOBOOK},
    {CDS_VIDEO_ITEM,        UPNP_ITEM_VIDEO},
    {CDS_MOVIE,             UPNP_ITEM_VIDEO_MOVIE},
    {CDS_VIDEO_BROADCAST,   UPNP_ITEM_VIDEO_VIDEOBROADCAST},
    {CDS_MUSIC_VIDEOCLIP,   UPNP_ITEM_VIDEO_MUSICVIDEOCLIP},
    {CDS_IMAGE_ITEM,        UPNP_ITEM_IMAGE},
    {CDS_PHOTO,             UPNP_ITEM_IMAGE_PHOTO},
    {CDS_PLAYLIST_ITEM,     UPNP_ITEM_PLAYLIST},
    {CDS_TEXT_ITEM,         UPNP_ITEM_TEXT},
    {CDS_CONTAINER,         UPNP_CONTIANER},
    {CDS_ALBUM,             UPNP_CONTIANER_ALBUM},
    {CDS_PHOTO_ALBUM,       UPNP_CONTIANER_ALBUM_PHOTO_ALBUM},
    {CDS_MUSIC_ALBUM,       UPNP_CONTIANER_ALBUM_MUSIC_ALBUM},
    {CDS_GENRE,             UPNP_CONTIANER_GENRE},
    {CDS_MUSIC_GENRE,       UPNP_CONTIANER_GENRE_MUSIC_GENRE},
    {CDS_MOVIE_GENRE,       UPNP_CONTIANER_GENRE_MOVIE_GENRE},
    {CDS_PLAYLIST_CONTAINER,UPNP_CONTIANER_PLAYLIST},
    {CDS_PERSON,            UPNP_CONTIANER_PERSON},
    {CDS_MUSIC_ARTIST,      UPNP_CONTIANER_PERSON_MUSIC_ARTIST},
    {CDS_STORAGE_SYSTEM,    UPNP_CONTIANER_STORAGESYSTEM},
    {CDS_STORAGE_VOLUME,    UPNP_CONTIANER_STORAGEVOLUME},
    {CDS_STORAGE_FOLDER,    UPNP_CONTIANER_STORAGEFOLDER},

    /*  PRIVATE CONTAINER TYPES  */
    {PRIVATE_AUDIO_ROOT,    PRIVATE_CONTIANER_AUDIO_ROOT},
    {PRIVATE_VIDEO_ROOT,    PRIVATE_CONTIANER_VIDEO_ROOT},
    {PRIVATE_IMAGE_ROOT,    PRIVATE_CONTIANER_IMAGE_ROOT},
    {PRIVATE_INTERNET_ROOT, PRIVATE_CONTIANER_INTERNET_ROOT},
    {PRIVATE_FOLDER_ROOT,   PRIVATE_CONTIANER_FOLDER_ROOT},
    {PRIVATE_GENRE_ROOT,    PRIVATE_CONTIANER_GENRE_ROOT},
    {PRIVATE_PUBLISHER_ROOT,PRIVATE_CONTIANER_PUBLISHER_ROOT},
    {PRIVATE_ALBUM_ROOT,    PRIVATE_CONTIANER_ALBUM_ROOT},
    {PRIVATE_PLAYLIST_ROOT, PRIVATE_CONTIANER_PLAYLIST_ROOT},
    {PRIVATE_ARTIST_ROOT,   PRIVATE_CONTIANER_ARTIST_ROOT},
    {PRIVATE_DATE_ROOT,     PRIVATE_CONTIANER_DATE_ROOT},
    {PRIVATE_ALL_ROOT,      PRIVATE_CONTIANER_ALL_ROOT},
    {PRIVATE_ALL_ITEM_TYPE, PRIVATE_ITEM_TYPE_ALL}
};

static SORT_BY_STRING l_sort_type[] =
{
    {NAV_SORT_NONE, "\0"},
    {NAV_SORT_TITLE,"dc:title"},
    {NAV_SORT_SCHEDULED_START_TIME, "upnp:scheduledStartTime"},
    {NAV_SORT_CHANNEL_NUMBER,   "upnp:channelNr"},      /*ULive01505195*/
    {NAV_SORT_DOWNLOAD_ENDTIME, "vx:X_pdlDownloadCompletionTime"},
    {NAV_SORT_SERIES_LINKED, "vx:X_isSeriesLinked"}, /*ULive01505195*/
    {NAV_SORT_EXPIRATION_TIME, "vx:X_expirationTime"} /*ULive01505195*/
};

static SORT_ORDER_STRING l_sort_order[] =
{
    {NAV_SORT_ORDER_NONE,   "\0"},
    {NAV_SORT_ASCENDING ,   "+"},
    {NAV_SORT_DESCENDING,   "-"}
};

static LOGICAL_OPERATOR_STRING l_logical_opr[] =
{
    {NAV_LOGICAL_OP_NONE,   ""},
    {NAV_LOGICAL_OP_AND,    " and "},
    {NAV_LOGICAL_OP_OR,     " or "}
};

static OPERATOR_STRING l_relational_opr[] =
{
    {NAV_OPERATOR_NONE,                 "\0"},
    {NAV_OPERATOR_LESS_THEN,            "<"},
    {NAV_OPERATOR_GREATER_THEN,         ">"},
    {NAV_OPERATOR_LESS_THEN_EQUAL_TO,   "<="},
    {NAV_OPERATOR_GREATER_THEN_EQUAL_TO,">="},
    {NAV_OPERATOR_EQUAL_TO,             "="},
    {NAV_OPERATOR_NOT_EQUAL_TO,         "!="},
    {NAV_OPERATOR_CONTAINS,             "contains"}
};

static SEARCH_BY_STRING l_search_type[] =
{
    {NAV_SEARCH_NONE,                        "\0"},
    {NAV_SEARCH_TITLE,                       "dc:title"},
    {NAV_SEARCH_DATE,                        "dc:date"},
    {NAV_SEARCH_SERIES_ID,                   "upnp:seriesID"},
    {NAV_SEARCH_RATING,                      "upnp:rating"},
    {NAV_SEARCH_RECORDED_START_DATE_TIME,    "upnp:recordedStartDateTime"},
    {NAV_SEARCH_CHANNEL_NR,                  "upnp:channelNr"},
    {NAV_SEARCH_GENRE,                       "vx:X_genre"},
    {NAV_SEARCH_EXTENDED_GENRE,              "vx:X_genre@extended"},
    {NAV_SEARCH_IPPV,                        "vx:X_flags@ippv"},
    {NAV_SEARCH_OPPV,                        "vx:X_flags@oppv"},
    {NAV_SEARCH_BOOKINGTYPE,                 "vx:X_bookingType"},
    {NAV_SEARCH_BOOKINGLOCK,                 "vx:X_bookingLock"},
    {NAV_SEARCH_KEEP,                        "vx:X_bookingKeep"},   /*Dixit - To be added*/
    {NAV_SEARCH_RECSTATUS,                   "vx:X_recStatus"},
    {NAV_SEARCH_CONTENT_STATUS,              "vx:X_recStatus@contentStatus"},/* Dixit - To be added - Usage not clear - Download status record status here*/
    {NAV_SEARCH_ISVIEWED,                    "vx:X_isViewed"},
    {NAV_SEARCH_ISCOLLAPSED,                 "vx:X_isCollapsed"},
    {NAV_SEARCH_PROP_FLAGS,                  " "            },               /* Dixit required for checking if PPV event contains FECM */
    {NAV_SEARCH_RECORDING_SHAREABLE,         "vx:X_systemShareable"},
    {NAV_SEARCH_FINAL_EXPIRY_DATE,           "vx:X_FinalExpiryDate"},
    {NAV_SEARCH_REMINDER_STATUS,             "vx:X_reminderStatus"},
    {NAV_SEARCH_DOWNLOAD_STATUS,             "vx:X_pdlDownloadStatus"},
    {NAV_SEARCH_BASE_TYPE,                   "vx:X_baseType"},
    {NAV_SEARCH_BOOKING_SOURCE,              "vx:X_bookingSource"},
    {NAV_SEARCH_PDL_CONTENT_TYPE,            "vx:X_PDLContentType"},
    {NAV_SEARCH_SUBSCRIPTION,                "vx:X_flags@subscription"},
    {NAV_SEARCH_CLEAR,                       "vx:X_flags@clear"},
    {NAV_SEARCH_HEP_PURCHASED,               "vx:X_flags@hep_purchased"},
    {NAV_SEARCH_SIGNUP_ID,                   "vx:X_SignupID"},
    {NAV_SEARCH_IS_SERIES_LINKED,            "vx:X_isSeriesLinked"},
    {NAV_SEARCH_GROUP_TYPE,                  "vx:X_groupType"}, /*ULive01505195*/
    {NAV_SEARCH_PROGRAM_ID,                  "upnp:programID"},
    {NAV_SEARCH_SCHD_START_TIME,             "upnp:scheduledStartTime"},
    {NAV_SEARCH_RECORD_TASK_ID,              "upnp:srsRecordTaskID"},
    {NAV_SEARCH_ALL,                         "*"}
};


/************************ Internal Function Prototypes ************************/

/*************************** Function Definitions ***************************/

/******************************************************************************
*
*  Function Name : NAV_BROWSEMGR_PrepareSearchCriteria
*
******************************************************************************/
/*!
*  \brief This function is used to prepare the search criteria for search
*         request
*
*  \param[in]  browse_request  - browse request sent from application
*              playlist_params - in case play from here use case
*              search_criteria - prepared search criteria
*              sort_order      - sort order is needed for index of file request
*              request_number  - type of request sent
*
*  \return  Returns the status of the request as NAV_API_STATUS.
*                  NAV_STATUS_OK - Successfully build up browse request params
*                  NAV_STATUS_NOT_OK - Failed to build browse request params
*                  NAV_STATUS_INVALID_PARAMS - in case of invalid parameters
*
******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_FilterParamSanity(NAV_BROWSE_FILTER * p_filter)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_USHORT l_index = 0;
    NAV_USHORT obj_type_max = sizeof(l_object_type)/sizeof(OBJECT_STRING);
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_FilterParamSanity");

    if(NULL != p_filter)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"obj_type_max: %d, number_of_filters:%d",
                obj_type_max, p_filter->number_of_filters));

        for(l_index = 0; (l_index < p_filter->number_of_filters); l_index++)
        {
            if(p_filter->filter[l_index] > obj_type_max)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Received Invalid Arguments...p_filter->filter[%d]:%d - obj_type_max:%d",
                        l_index, p_filter->filter[l_index], obj_type_max));
                nav_status = NAV_STATUS_INVALID_PARAMS;
                break;
            }
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Browse Filter pointer is NULL"));
        nav_status = NAV_STATUS_INVALID_PARAMS;
    }

    return nav_status;
}

static NAV_ULONG NAV_BROWSEMGR_GetSearchCriteriaStringLength(NAV_BROWSEMGR_BROWSE_PARAM * src_params)
{
    NAV_ULONG alloc_length = 0;
    NAV_SHORT icount = 0;
    NAV_BROWSE_FILTER * p_filter = &(src_params->browse_request->browse_filter);

    if(NAV_STATUS_OK == NAV_BROWSEMGR_FilterParamSanity(p_filter))
    {
        for(icount = 0; ((icount < p_filter->number_of_filters) && ((NAV_USHORT)CDS_DUMMY != p_filter->filter[icount])); icount++)
        {
            alloc_length += NAV_STRLEN(NAV_SEARCH_CRITERIA_CLASS_STR) + NAV_STRLEN(l_object_type[p_filter->filter[icount]].obj_string_value);
            alloc_length += NAV_STRLEN(NAV_SEARCH_CRITERIA_SEPERATOR_STR);
            alloc_length += NAV_STRLEN(NAV_SEARCH_CRITERIA_CLASS_STR) + NAV_STRLEN(l_object_type[p_filter->filter[icount]].obj_string_value);
        }
        alloc_length += NAV_STRLEN(NAV_SEARCH_CRITERIA_PARENT_ID_STR) + NAV_STRLEN(src_params->browse_request->object_id) + 5;
    }

    return alloc_length;
}

static NAV_ULONG NAV_BROWSEMGR_GetSearchCriteriaOrderStringLength(void)
{
    /*Ref: NAV_MAX_STR_LEN - Is for File Name string length */
    return (NAV_STRLEN(NAV_SORT_ORDER_TEXT_STR) + NAV_MAX_STR_LEN + 5);
}

NAV_ULONG NAV_BROWSEMGR_GetAllocLengthOfCriteriaStr(NAV_BROWSEMGR_BROWSE_PARAM * src_params)
{
    NAV_ULONG alloc_length = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_FrameSearchCriteria");

    alloc_length = NAV_BROWSEMGR_GetSearchCriteriaStringLength(src_params);
    alloc_length += NAV_BROWSEMGR_GetSearchCriteriaOrderStringLength();

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Alloced Memory Length: %ld", alloc_length));

    return alloc_length;
}

NAV_API_STATUS NAV_BROWSEMGR_FrameSearchCriteria(NAV_BROWSE_REQUEST *browse_request,
                                                 NAV_UBYTE *search_criteria)
{
    NAV_API_STATUS ret_status = NAV_STATUS_NOT_OK;
    NAV_INT32 icount = 0;
    NAV_UBYTE *temp_ptr = search_criteria;
    NAV_BROWSE_FILTER * p_filter = &(browse_request->browse_filter);
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_FrameSearchCriteria");

    ret_status = NAV_BROWSEMGR_FilterParamSanity(p_filter);
    if(NAV_STATUS_OK == ret_status)
    {
        sprintf((char *)temp_ptr, "upnp:class derivedfrom %s", l_object_type[p_filter->filter[0]].obj_string_value);

        for(icount = 1; ((icount < p_filter->number_of_filters) && ((NAV_USHORT)CDS_DUMMY != p_filter->filter[icount])); icount++)
        {
            strcat(( char *)search_criteria, " or ");
            temp_ptr = search_criteria + NAV_STRLEN(search_criteria);

            sprintf((char *)temp_ptr, "upnp:class derivedfrom %s", l_object_type[p_filter->filter[icount]].obj_string_value);
        }
        temp_ptr = search_criteria + NAV_STRLEN(search_criteria);
        sprintf((char *)temp_ptr, " and @parentID = %s", browse_request->object_id);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Search Criteria String: [%s]", search_criteria));
    return ret_status;
}

static void NAV_BROWSEMGR_FramePlaylistFilename(NAV_UBYTE * p_file_name, NAV_PLYALIST_PARAMETERS *playlist_params)
{
    NAV_UBYTE incr_length = 0;
    NAV_ULONG l_index = 0 ;

    if(playlist_params->name_of_file.string != NULL)
    {
        for(l_index = 0; l_index < playlist_params->name_of_file.string_len; l_index++)
        {
            if(playlist_params->name_of_file.string[l_index] == '"')
            {
                p_file_name[l_index+incr_length] = '\\';
                incr_length++;
            }
            p_file_name[l_index+incr_length]=playlist_params->name_of_file.string[l_index];
        }
        playlist_params->name_of_file.string_len += incr_length;
    }
}

NAV_API_STATUS NAV_BROWSEMGR_AppendPlaylistCriteria(NAV_PLYALIST_PARAMETERS *playlist_params,NAV_UBYTE request_number,
                                                 NAV_UBYTE *search_criteria, NAV_PARAM_SORT_ORDER sort_order)
{
    NAV_UBYTE *p_temp_ptr = NULL;
    NAV_UBYTE file_name[NAV_MAX_STR_LEN] = NAV_EMPTY_STR;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_AppendPlaylistCriteria");

    request_number = request_number; /*To avoid PC Lint warnings*/

    NAV_BROWSEMGR_FramePlaylistFilename(&(file_name[0]), playlist_params);

    p_temp_ptr = search_criteria + NAV_STRLEN((char *)search_criteria);
    if(NAV_SORT_ASCENDING == sort_order)
    {
        sprintf((char *)p_temp_ptr, " and dc:title <= \"%s\"", (unsigned char *)file_name);
    }
    else
    {
        sprintf((char *)p_temp_ptr, " and dc:title >= \"%s\"", (unsigned char *)file_name);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Sort Order String: [%s]", search_criteria));
    return NAV_STATUS_OK;
}

/******************************************************************************
*
*  Function Name : NAV_SEARCHMGR_PrepareSearchCriteria
*
******************************************************************************/
/*!
*  \brief This function is used to prepare the search criteria for search
*         request
*
*  \param[in]  search_request  - search request sent from application
*              playlist_params - in case play from here use case
*              search_criteria - prepared search criteria
*              sort_order      - sort order is needed for index of file request
*              request_number  - type of request sent
*
*  \return  Returns the status of the request as NAV_API_STATUS.
*                  NAV_STATUS_OK - Successfully build up search request params
*                  NAV_STATUS_NOT_OK - Failed to build search request params
*                  NAV_STATUS_INVALID_PARAMS - in case of invalid parameters
*
******************************************************************************/
static NAV_BOOL NAV_SEARCHMGR_IsSearchAllConfigured(NAV_SEARCH_SEARCH_CRITERIA  *p_search_criteria)
{
    NAV_BOOL ret_status = NAV_FALSE;

    if(NAV_SEARCH_ALL == p_search_criteria->search_by[0])
        ret_status = NAV_TRUE;

    return ret_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_CopySearchAllCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr)
{
    sprintf((char *)p_hdlr->p_search_criteria, "%s", l_search_type[NAV_SEARCH_ALL].search_by_string_value);
    return NAV_STATUS_OK;
}

static NAV_BOOL NAV_SEARCHMGR_IsPBagSearchCriteriaValid(NAV_SEARCH_SEARCH_CRITERIA *p_pbag)
{
    NAV_BOOL ret_status = NAV_FALSE;

    if(p_pbag->no_of_values > 0)
        ret_status = NAV_TRUE;

    return ret_status;
}

#if 0 /*Reference: This function shall be reused*/
static void NAV_SEARCHMGR_StartCriteriaStr(NAV_UBYTE *p_str)
{
    sprintf((char *)p_str, "%s",NAV_OPEN_BRACKET_STR);
}
#endif
static void NAV_SEARCHMGR_EndCriteriaStr(NAV_UBYTE *p_str)
{
    sprintf((char *)p_str, "%s",NAV_CLOSE_BRACKET_STR);
}

static void NAV_SEARCHMGR_StartAppendingCriteriaStr(NAV_UBYTE *p_str)
{
   strcat(( char *)p_str, " and (");
}

/******************************************************************************
*
*  Function Name : NAV_SEARCHMGR_IsGroupingRequired
*
******************************************************************************/
/*!
*  \brief This function is used to prepare the search criteria for search
*         request
*
*  \param[in]  search_request  - search request sent from application
*              playlist_params - in case play from here use case
*              search_criteria - prepared search criteria
*              sort_order      - sort order is needed for index of file request
*              request_number  - type of request sent
*
*  \return  Returns the status of the request as NAV_API_STATUS.
*                  NAV_STATUS_OK - Successfully build up search request params
*                  NAV_STATUS_NOT_OK - Failed to build search request params
*                  NAV_STATUS_INVALID_PARAMS - in case of invalid parameters
*
******************************************************************************/
NAV_BOOL NAV_SEARCHMGR_IsGroupingRequired(NAV_BOOL group_value)
{
    if(group_value)
        return NAV_TRUE;
    else
        return NAV_FALSE;
}


static NAV_API_STATUS NAV_SEARCHMGR_CopyPBagSearchCriteriaParams(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr,
                                                                 NAV_SEARCH_SEARCH_CRITERIA *p_pbag)
{
    NAV_UBYTE icount = 0;
    NAV_API_STATUS nav_status = NAV_STATUS_INVALID_PARAMS;
    NAV_UBYTE * p_buffer = p_hdlr->p_search_criteria;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_CopyPBagSearchCriteriaParams");

    if(NAV_TRUE == NAV_SEARCHMGR_IsPBagSearchCriteriaValid(p_pbag))
    {
        /*NAV_SEARCHMGR_StartCriteriaStr(p_buffer);*/
        /*p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);*/

        for(icount = 0; icount < p_pbag->no_of_values; icount++)
        {
            if((icount  == 0) || NAV_SEARCHMGR_IsGroupingRequired((NAV_BOOL)p_pbag->group_count[icount - 1]))
            {
                sprintf((char *)p_buffer, "%s","(");
                    p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);
            }

            if( NAV_SEARCHMGR_IsGroupingRequired((NAV_BOOL)p_pbag->group_start[icount]))
            {
                sprintf((char *)p_buffer, "%s","(");
                p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);
            }

            sprintf((char *)p_buffer, "%s %s \"%s\"",
                        (unsigned char *)l_search_type[p_pbag->search_by[icount]].search_by_string_value,
                        (unsigned char *)l_relational_opr[p_pbag->operator[icount]].operator_string_value,
                        (unsigned char *)(p_pbag->value[icount]));

            p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);

            if( NAV_SEARCHMGR_IsGroupingRequired((NAV_BOOL)p_pbag->group_end[icount]))
            {
                sprintf((char *)p_buffer, "%s",")");
                p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);
            }

            if(NAV_SEARCHMGR_IsGroupingRequired((NAV_BOOL)p_pbag->group_count[icount]))
            {
                sprintf((char *)p_buffer, "%s",")");
                p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);
            }


            sprintf((char *)p_buffer, "%s",(unsigned char *)l_logical_opr[p_pbag->logical_operator[icount]].logical_op_string_value);
            p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);
        }

        /*NAV_SEARCHMGR_EndCriteriaStr(p_buffer);*/
        /*p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);*/

        nav_status = NAV_STATUS_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "p_hdlr->p_search_criteria: %s", p_hdlr->p_search_criteria));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return Status: %d", nav_status));

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_TRUE == NAV_SEARCHMGR_IsSearchAllConfigured(&(p_hdlr->pbag_search_criteria)))
        nav_status = NAV_SEARCHMGR_CopySearchAllCriteria(p_hdlr);
    else
        nav_status = NAV_SEARCHMGR_CopyPBagSearchCriteriaParams(p_hdlr, &(p_hdlr->pbag_search_criteria));

#ifdef ENABLE_EXTD_DBG
    NAV_COMMON_PrintString((NAV_UBYTE *)__FUNCTION__, p_hdlr->p_search_criteria);
#endif

    return nav_status;
}

static NAV_BOOL NAV_SEARCHMGR_IsSearchAllItemConfigured(NAV_SEARCH_REQD_ASSET_TYPE * pbag)
{
    NAV_BOOL ret_status = NAV_FALSE;
    NAV_USHORT icount = 0;

    for(icount = 0; icount < pbag->no_of_values; icount++)
    {
        if(PRIVATE_ALL_ITEM_TYPE == pbag->reqd_asset_type[icount])
        {
            ret_status = NAV_TRUE;
            break;
        }
    }
    return ret_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_ValidatePBagAssetType(NAV_SEARCH_REQD_ASSET_TYPE * pbag)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_USHORT icount = 0;

    for(icount = 0; icount < pbag->no_of_values; icount++)
    {
        if(CDS_DUMMY == pbag->reqd_asset_type[icount])
        {
            nav_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }
    }
    return nav_status;
}

static void NAV_SEARCHMGR_FrameAssetTypeStr(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr, NAV_SEARCH_REQD_ASSET_TYPE * pbag)
{
    NAV_UBYTE * p_buffer = NULL;
    NAV_USHORT icount = 0;

    if(pbag->no_of_values > 0)
    {
        NAV_SEARCHMGR_StartAppendingCriteriaStr(p_hdlr->p_search_criteria);
        p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);

        for(icount = 0; icount < pbag->no_of_values; icount++)
        {
            sprintf((char *)p_buffer, "upnp:class derivedfrom %s%s",
            (unsigned char *)l_object_type[pbag->reqd_asset_type[icount]].obj_string_value,
            (unsigned char *)l_logical_opr[pbag->logical_operator[icount]].logical_op_string_value);

            p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);
        }
        NAV_SEARCHMGR_EndCriteriaStr(p_buffer);
        p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_search_criteria);
    }
#ifdef ENABLE_EXTD_DBG
    NAV_COMMON_PrintString((NAV_UBYTE *)__FUNCTION__, p_buffer);
#endif
}

static NAV_API_STATUS NAV_SEARCHMGR_AppendAssetType(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK; /*Return SUCCESS if param not configured in PBag*/
    p_hdlr = p_hdlr; /*To avoid PC Lint warnings*/

    if(NAV_FALSE == NAV_SEARCHMGR_IsSearchAllItemConfigured(&(p_hdlr->pbag_asset_type)))
    {
        nav_status = NAV_SEARCHMGR_ValidatePBagAssetType(&(p_hdlr->pbag_asset_type));
        if(NAV_STATUS_OK == nav_status)
        {
            NAV_SEARCHMGR_FrameAssetTypeStr(p_hdlr, &(p_hdlr->pbag_asset_type));
        }
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FrameSortCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr)
{
    NAV_USHORT icount = 0;
    NAV_UBYTE * p_buffer = p_hdlr->p_sort_criteria ;
    NAV_SEARCH_SORT_CRITERIA * pbag = &(p_hdlr->pbag_sort_criteria);

    sprintf((char *)p_buffer, "%s%s",
            (unsigned char *)l_sort_order[pbag->sort_order[0]].sort_order_string_value,
            (unsigned char *)l_sort_type[pbag->sort_by[0]].sort_by_string_value);
    p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_sort_criteria);

    for(icount = 1; icount < pbag->no_of_values; icount++)
    {
        sprintf((char *)p_buffer, "%s", NAV_COMMA_SEPERATOR_STR);
        p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_sort_criteria);

        sprintf((char *)p_buffer, "%s%s",
                (unsigned char *)l_sort_order[pbag->sort_order[icount]].sort_order_string_value,
                (unsigned char *)l_sort_type[pbag->sort_by[icount]].sort_by_string_value);
        p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_sort_criteria);
    }
#ifdef ENABLE_EXTD_DBG
    NAV_COMMON_PrintString((NAV_UBYTE *)__FUNCTION__, p_hdlr->p_sort_criteria);
#endif
    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_FrameFilterCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR *p_hdlr)
{
    NAV_USHORT icount = 0;
    NAV_UBYTE * p_buffer = p_hdlr->p_filter_criteria;
    NAV_SEARCH_REQD_FILTERS * pbag = &(p_hdlr->pbag_filter_criteria);

    sprintf((char *)p_buffer, "%s",
            (unsigned char *)l_filter_type[pbag->filter_type[0]].filter_type_string_value);
    p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_filter_criteria);

    for(icount = 1; icount < pbag->no_of_values; icount++)
    {
        sprintf((char *)p_buffer, "%s", NAV_COMMA_SEPERATOR_STR);
        p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_filter_criteria);

        sprintf((char *)p_buffer, "%s",
                (unsigned char *)l_filter_type[pbag->filter_type[icount]].filter_type_string_value);
        p_buffer = NAV_INCREMENT_BY_STRLEN(p_hdlr->p_filter_criteria);
    }
#ifdef ENABLE_EXTD_DBG
    NAV_COMMON_PrintString((NAV_UBYTE *)__FUNCTION__, p_hdlr->p_filter_criteria);
#endif
    return NAV_STATUS_OK;
}

NAV_API_STATUS NAV_SEARCHMGR_PrepareSearchCriteria(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    NAV_UBYTE l_index = 0;
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_PrepareSearchCriteria");
    NAV_LOG_ENTRY();

    while((NAV_FP_CriteriaStrConstructors[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_CriteriaStrConstructors[l_index](p_param_hdlr);
        l_index++;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return Status: %d", nav_status));
    NAV_LOG_EXIT();
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_CreateSearchRequest
 *
 ******************************************************************************/
/*!
 *  \brief This function is used to create/fill a search request parameters
 *
 *  \param[in]  search_parameters  - input parameters *
 *              playlist_params -  input parameters(playfromhere use-case)
 *              request_number  - type of request sent
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up search request params
 *                  NAV_STATUS_NOT_OK - Failed to build search request params
 *                  NAV_STATUS_INVALID_PARAMS - in case of invalid parameters
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_SEARCHMGR_SearchRequestSanity(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NULL != p_hdlr->p_param_hdlr->p_search_param->search_request)
        nav_status = NAV_STATUS_OK;

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillSearchCriteriaPtr(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr,
                                                          NAV_ULONG alloc_len)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    p_param_hdlr->p_search_criteria = (NAV_UBYTE *)NAV_PORT_malloc(alloc_len);
    if(NULL != p_param_hdlr->p_search_criteria)
    {
        memset(p_param_hdlr->p_search_criteria, 0, alloc_len);
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillSearchCriteriaParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ULONG alloc_len = 0;

    if(NAV_STATUS_OK == NAV_COMMON_GetAggParamFromParamBag(p_param_hdlr->p_search_param->parameter_bag,
                          NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE,(&(p_param_hdlr->pbag_asset_type))))
    {
        alloc_len = p_param_hdlr->pbag_asset_type.no_of_values * NAV_MAX_SEARCH_SUB_STR_LEN;
    }

    nav_status = NAV_COMMON_GetAggParamFromParamBag(p_param_hdlr->p_search_param->parameter_bag,
                          NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA,(&(p_param_hdlr->pbag_search_criteria)));
    if(NAV_STATUS_OK == nav_status)
    {
        alloc_len += p_param_hdlr->pbag_search_criteria.no_of_values * NAV_MAX_SEARCH_SUB_STR_LEN;
        nav_status = NAV_SEARCHMGR_FillSearchCriteriaPtr(p_param_hdlr, alloc_len);
    }
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillSortCriteriaPtr(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ULONG alloc_len = 0;

    alloc_len = p_param_hdlr->pbag_sort_criteria.no_of_values * NAV_MAX_SEARCH_SUB_STR_LEN;

    p_param_hdlr->p_sort_criteria = (NAV_UBYTE *)NAV_PORT_malloc(alloc_len);
    if(NULL != p_param_hdlr->p_sort_criteria)
    {
        memset(p_param_hdlr->p_sort_criteria, 0, alloc_len);
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillSortCriteriaParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_COMMON_GetAggParamFromParamBag(p_param_hdlr->p_search_param->parameter_bag,
                          NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA,(&(p_param_hdlr->pbag_sort_criteria)));
    if(NAV_STATUS_OK == nav_status)
    {
        nav_status = NAV_SEARCHMGR_FillSortCriteriaPtr(p_param_hdlr);
    }
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillFilterCriteriaPtr(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ULONG alloc_len = 0;

    alloc_len = p_param_hdlr->pbag_filter_criteria.no_of_values * NAV_MAX_SEARCH_SUB_STR_LEN;

    p_param_hdlr->p_filter_criteria = (NAV_UBYTE *)NAV_PORT_malloc(alloc_len);
    if(NULL != p_param_hdlr->p_filter_criteria)
    {
        memset(p_param_hdlr->p_filter_criteria, 0, alloc_len);
        nav_status = NAV_STATUS_OK;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillFilterCriteriaParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_COMMON_GetAggParamFromParamBag(p_param_hdlr->p_search_param->parameter_bag,
                             NAV_PARAM_TYPE_SEARCH_FILTERS,(&(p_param_hdlr->pbag_filter_criteria)));
    if(NAV_STATUS_OK == nav_status)
    {
        nav_status = NAV_SEARCHMGR_FillFilterCriteriaPtr(p_param_hdlr);
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillSearchConfigParam(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_COMMON_GetAggParamFromParamBag(p_param_hdlr->p_search_param->parameter_bag,
                             NAV_PARAM_TYPE_SEARCH_CONFIGURATION,(&(p_param_hdlr->pbag_search_config)));

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillSearchRequestParam(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_index = 0;

    while((NAV_FP_FillSearchRequestParamHdlr[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_FillSearchRequestParamHdlr[l_index](p_hdlr->p_param_hdlr);
        l_index++;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FillCriteriaStringParam(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_SEARCHMGR_PrepareSearchCriteria(p_hdlr->p_param_hdlr);
    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchRequestParam(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_index = 0;

    while((NAV_FP_FrameSearchRequestParamHdlr[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_FrameSearchRequestParamHdlr[l_index](p_hdlr);
        l_index++;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SEARCHMGR_FrameSearchRequestXML(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    SEARCH_PARAMS * p_params = NULL;
    SYSTEMUTIL_XML_Element_t xml_element;
    NAV_UBYTE cnt = 0;

    /* Append New Child element corresponding to its NameSpace */
    nav_status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) *p_hdlr->p_action_doc,
                                                 (const NAV_UBYTE *)p_hdlr->p_action_name,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_NAME_STR,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_CDS_VALUE_STR,
                                                 (SYSTEMUTIL_XML_Element_t *) &xml_element);
    if(NAV_STATUS_OK == nav_status)
    {/* Append all the sub element parameters of the action request */
        p_params = &(p_hdlr->xml_src_param.search_params);

        while((cnt < SEARCH_PARAM_COUNT) && (NAV_STATUS_OK == nav_status))
        {
            nav_status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t) xml_element,
                                                               (NAV_UBYTE *)p_params->param_name[cnt],
                                                               (NAV_UBYTE *)p_params->param_value[cnt],
                                                                NULL);
            cnt++;
        }
    }
    return nav_status;
}

NAV_API_STATUS NAV_SEARCHMGR_SetContainerID(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_SetContainerID");

    NAV_STRCPY(p_hdlr->xml_src_param.search_params.param_name[0], NAV_CONTAINER_ID_STR);
    p_hdlr->xml_src_param.search_params.param_value[0] = p_hdlr->p_param_hdlr->pbag_search_config.object_id;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "container Id string  p_hdlr->xml_src_param.search_params.param_name[0]: %s", p_hdlr->xml_src_param.search_params.param_name[0]));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "pbag_search_config.object_id    p_hdlr->xml_src_param.search_params.param_value[0]: %s", p_hdlr->xml_src_param.search_params.param_value[0]));

    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_SetSearchCriteria(NAV_SEARCH_REQ_HDLR *p_hdlr)
{

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_SetSearchCriteria");


    NAV_STRCPY(p_hdlr->xml_src_param.search_params.param_name[1], NAV_SEARCH_CRITERIA_STR);
    p_hdlr->xml_src_param.search_params.param_value[1] = p_hdlr->p_param_hdlr->p_search_criteria;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Search criteria string  p_hdlr->xml_src_param.search_params.param_name[1]: %s", p_hdlr->xml_src_param.search_params.param_name[1]));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "search criteria    p_hdlr->xml_src_param.search_params.param_value[1]: %s", p_hdlr->xml_src_param.search_params.param_value[1]));



    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_SetFilterCriteria(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_SetFilterCriteria");


    NAV_STRCPY(p_hdlr->xml_src_param.search_params.param_name[2], NAV_FILTER_STR);
    p_hdlr->xml_src_param.search_params.param_value[2] = p_hdlr->p_param_hdlr->p_filter_criteria;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Filter String  p_hdlr->xml_src_param.search_params.param_name[2]: %s", p_hdlr->xml_src_param.search_params.param_name[2]));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "filter criteria    p_hdlr->xml_src_param.search_params.param_value[2]: %s", p_hdlr->xml_src_param.search_params.param_value[2]));



    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_SetStartingIndex(NAV_SEARCH_REQ_HDLR *p_hdlr)
{

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_SetStartingIndex");


    NAV_STRCPY(p_hdlr->xml_src_param.search_params.param_name[3], NAV_START_INDEX_STR);

    sprintf((char *)p_hdlr->xml_src_param.start_index_str,"%d",
             p_hdlr->p_param_hdlr->p_search_param->search_request->starting_index);
    p_hdlr->xml_src_param.search_params.param_value[3] = p_hdlr->xml_src_param.start_index_str;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Start Index String  p_hdlr->xml_src_param.search_params.param_name[3]: %s", p_hdlr->xml_src_param.search_params.param_name[3]));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "start index string  p_hdlr->xml_src_param.search_params.param_value[3]: %s", p_hdlr->xml_src_param.search_params.param_value[3]));



    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_SetRequestCount(NAV_SEARCH_REQ_HDLR *p_hdlr)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_SetRequestCount");


    NAV_STRCPY(p_hdlr->xml_src_param.search_params.param_name[4], NAV_REQUESTED_COUNT_STR);
    sprintf((char *)p_hdlr->xml_src_param.request_count_str,"%d",
            p_hdlr->p_param_hdlr->p_search_param->search_request->requested_count);
    p_hdlr->xml_src_param.search_params.param_value[4] = p_hdlr->xml_src_param.request_count_str;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "requested Count string p_hdlr->xml_src_param.search_params.param_name[4]: %s", p_hdlr->xml_src_param.search_params.param_name[4]));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "request count string  p_hdlr->xml_src_param.search_params.param_value[4]: %s", p_hdlr->xml_src_param.search_params.param_value[4]));



    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_SetSortCriteria(NAV_SEARCH_REQ_HDLR *p_hdlr)
{

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_SetSortCriteria");


    NAV_STRCPY(p_hdlr->xml_src_param.search_params.param_name[5], NAV_SORT_CRITERIA_STR);
    p_hdlr->xml_src_param.search_params.param_value[5] = p_hdlr->p_param_hdlr->p_sort_criteria;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Sort criteria string p_hdlr->xml_src_param.search_params.param_name[5]: %s", p_hdlr->xml_src_param.search_params.param_name[5]));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "sort criteria string  p_hdlr->xml_src_param.search_params.param_value[5]: %s", p_hdlr->xml_src_param.search_params.param_value[5]));



    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_InitCriteriaParamHdlr(NAV_SEARCH_CRITERIA_PARAM_HDLR ** p_param_hdlr,
                                                          NAV_SEARCHMGR_SEARCH_PARAM *p_src_param)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SEARCH_CRITERIA_PARAM_HDLR * p_hdlr = NULL;

    p_hdlr = NAV_PORT_malloc(sizeof(NAV_SEARCH_CRITERIA_PARAM_HDLR));
    if(NULL != p_hdlr)
    {
        memset(p_hdlr, 0, sizeof(NAV_SEARCH_CRITERIA_PARAM_HDLR));
        p_hdlr->p_search_param = p_src_param;
        (*p_param_hdlr) = p_hdlr;
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static void NAV_SEARCHMGR_InitActionRequestHdlr(NAV_SEARCH_REQ_HDLR *p_action_req_hdlr,
                                                NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr,
                                                SYSTEMUTIL_XML_Document_t * p_action_doc,
                                                NAV_UBYTE *p_action_name)
{
    memset(p_action_req_hdlr, 0, sizeof(NAV_SEARCH_REQ_HDLR));
    p_action_req_hdlr->p_param_hdlr = p_param_hdlr;
    p_action_req_hdlr->p_action_doc = p_action_doc;
    p_action_req_hdlr->p_action_name = p_action_name;
}

static void NAV_SEARCHMGR_DestroyFilterCriteria(NAV_UBYTE * p_filter_criteria)
{
    if(NULL != p_filter_criteria)
        NAV_PORT_free(p_filter_criteria);
}

static void NAV_SEARCHMGR_DestroySearchCriteria(NAV_UBYTE * p_search_criteria)
{
    if(NULL != p_search_criteria)
        NAV_PORT_free(p_search_criteria);
}

static void NAV_SEARCHMGR_DestroySortCriteria(NAV_UBYTE * p_sort_criteria)
{
    if(NULL != p_sort_criteria)
        NAV_PORT_free(p_sort_criteria);
}

static void NAV_SEARCHMGR_DestroyCriteriaParamHdlr(NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr)
{
    if(NULL != p_param_hdlr)
    {
        NAV_SEARCHMGR_DestroyFilterCriteria(p_param_hdlr->p_filter_criteria);
        NAV_SEARCHMGR_DestroySearchCriteria(p_param_hdlr->p_search_criteria);
        NAV_SEARCHMGR_DestroySortCriteria(p_param_hdlr->p_sort_criteria);

        NAV_PORT_free(p_param_hdlr);
    }
}

NAV_API_STATUS NAV_SEARCHMGR_CreateSearchRequest(NAV_SEARCHMGR_SEARCH_PARAM *search_parameters,
                                                 SYSTEMUTIL_XML_Document_t * p_action_doc,
                                                 NAV_UBYTE *p_action_name)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_index = 0;
    NAV_SEARCH_CRITERIA_PARAM_HDLR * p_param_hdlr = NULL;
    NAV_SEARCH_REQ_HDLR action_req_hdlr;

    nav_status = NAV_SEARCHMGR_InitCriteriaParamHdlr(&p_param_hdlr, search_parameters);
    NAV_SEARCHMGR_InitActionRequestHdlr(&action_req_hdlr, p_param_hdlr, p_action_doc, p_action_name);

    while((NAV_FP_CreateSearchRequestHdlrs[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_CreateSearchRequestHdlrs[l_index](&action_req_hdlr);
        l_index++;
    }

    NAV_SEARCHMGR_DestroyCriteriaParamHdlr(p_param_hdlr);

    return nav_status;
}

/*******************************************************************************
*
*  Function Name : NAV_SOAP_ParseRequested_Metadata
*
*******************************************************************************/
/*!
*  \brief    :This function parses, calls applications callback if response
*             for NAV_PLAYLIST_INDEX_PARAM_REQUEST is received
*
*  \param[in]: payload       - upnp's callback data
*  \param[in]: upnp_cookie   - index of g_simultaneous_playlist array
*
*  \return   : None
*******************************************************************************/
static NAV_LIST_INDEX NAV_PLAYLIST_GetRequestTypeIndex(NAV_UBYTE req_type)
{
    NAV_LIST_INDEX ret_value = NAV_INDEX_MAX;

    if(NAV_PLAYLIST_TOTAL_PARAM_REQUEST == req_type)
        ret_value = NAV_INDEX_0;
    else if(NAV_PLAYLIST_INDEX_PARAM_REQUEST == req_type)
        ret_value = NAV_INDEX_1;

    return ret_value;
}

static void NAV_PLAYLIST_UpdPlaylistTotalStatus(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr)
{
    NAV_BROWSEMGR_PLAYLIST_PARAM * p_cookie = p_parse_hdlr->p_resp_hdlr->p_cookie;
    NAV_PLYALIST_CALLBACK_DATA *playlist_response = NULL;
    NAV_PLYALIST_PARAMETERS *playlist_params = NULL;
    NAV_BROWSE_GETSESSIONPROPERTIES_PL *p_payload = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_PLAYLIST_UpdPlaylistTotalStatus");

    playlist_params = (NAV_PLYALIST_PARAMETERS *)p_cookie->properties->data.aggr_data.data;
    /*Copy response status to Application memory area*/
    playlist_response = (NAV_PLYALIST_CALLBACK_DATA *)playlist_params->application_mem.allocated_memory;
    playlist_response->total_count = p_parse_hdlr->total_matches;
    p_cookie->properties->status = NAV_QUERY_STATUS_OK;

    if(NAV_STATUS_OK == NAV_BROWSEMGR_Prepareplaylistpld(p_cookie->session_handle, p_cookie->properties,
                                           p_cookie->getsessionprop_callback,p_cookie->user_ctx,(&p_payload)))
    {/* Send the Next Request to Server i.e. To find Index of file Request */
        if(NAV_STATUS_OK != NAV_BROWSEMGR_GetPlaylistHandler(p_payload, NAV_PLAYLIST_INDEX_PARAM_REQUEST))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_CRITICAL, "NAV_BROWSEMGR_GetPlaylistHandler() Failed"));
        }
    }
}

static void NAV_PLAYLIST_UpdPlaylistIndexStatus(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr)
{
    NAV_BROWSEMGR_PLAYLIST_PARAM  * p_cookie = p_parse_hdlr->p_resp_hdlr->p_cookie;
    NAV_PLYALIST_CALLBACK_DATA *playlist_response = NULL;
    NAV_PLYALIST_PARAMETERS *playlist_params = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_PLAYLIST_UpdPlaylistIndexStatus");

    playlist_params = (NAV_PLYALIST_PARAMETERS *)p_cookie->properties->data.aggr_data.data;
    /*Copy response status to Application memory area*/
    playlist_response = (NAV_PLYALIST_CALLBACK_DATA *)playlist_params->application_mem.allocated_memory;
    playlist_response->index_of_file = p_parse_hdlr->total_matches;
    p_cookie->properties->status = NAV_QUERY_STATUS_OK;

    if(NAV_STATUS_OK != p_cookie->getsessionprop_callback(NAV_SESSION_TYPE_BROWSE_SESSION,p_cookie->session_handle,
                                                    p_cookie->properties, NAV_PLAYLIST_TOTAL_PARAM_REQUEST))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Failed to update UPNP failure response to application"));
    }
}

static void NAV_PLAYLIST_UpdateMetaData(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr)
{
    NAV_LIST_INDEX l_index = NAV_INDEX_MAX;

    l_index = NAV_PLAYLIST_GetRequestTypeIndex(p_parse_hdlr->p_resp_hdlr->p_cookie->int_request_number);
    if(NAV_INDEX_MAX != l_index)
        NAV_FP_PlaylistMetaDataUpdateHdlr[l_index](p_parse_hdlr);
}

static void NAV_PLAYLIST_FetchMetaData(NAV_PLAYLIST_PARSE_RESP_HDLR * p_parse_hdlr)
{
    NAV_UBYTE *p_tmp_buf = NULL;
    NAV_WRAPPER_ACTION_RESPONSE *p_event = NULL;

    p_parse_hdlr->total_matches = 0;
    p_event = (NAV_WRAPPER_ACTION_RESPONSE *) (p_parse_hdlr->p_resp_hdlr->p_callback_param->event);

    p_tmp_buf = NAV_DlnaUtil_GetFirstDocumentItem(p_event->ActionResult, (const NAV_UBYTE *)UPNP_TOTAL_MATCHES_STR);
    if(NULL != p_tmp_buf)
    {
        p_parse_hdlr->total_matches = (NAV_USHORT)atoi((const char *) p_tmp_buf);
        free(p_tmp_buf); /*TODO Need to be updated*/
    }
}

void NAV_SOAP_ParseRequested_Metadata(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr, const char *requested_metadata)
{
    NAV_PLAYLIST_PARSE_RESP_HDLR parse_playlist_hdlr;
    NAV_UBYTE l_index = 0;

    requested_metadata = requested_metadata; /*To avoid PC Lint warnings*/

    parse_playlist_hdlr.p_resp_hdlr = p_resp_hdlr;
    parse_playlist_hdlr.total_matches = 0;

    while(NAV_FP_ParsePlaylistResponseHdlr[l_index] != NULL)
    {
        NAV_FP_ParsePlaylistResponseHdlr[l_index](&parse_playlist_hdlr);
        l_index++;
    }

    /*CQ 1126327 - [IL] - STB gets reboots after selecting 200104 Error on a specific scenario.*/
    NAV_BROWSEMGR_RemoveSimlPlaylistSession(p_resp_hdlr->p_cookie->index);
}

/*******************************************************************************
*
*  Function Name : NAV_SOAP_Playlist_ProcessUpnpResponse
*
*******************************************************************************/
/*!
*  \brief    :This function processes the response received for particular
*             playlist request
*
*  \param[in]: payload_type *  - Type of payload
*  \param[in]: pHandler_param  - Payload sent by upnp callback function
*
*   \return Other  NAV_STATUS_NOT_OK value if an error occured.
*   \return           NAV_STATUS_INVALID_PARAMS, invalid parameters
*   \return         NAV_STATUS_NOT_OK - if success
*
*******************************************************************************/
static NAV_API_STATUS NAV_PLAYLIST_ValidateCookieParam(NAV_BROWSEMGR_PLAYLIST_PARAM  * p_cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    if(NULL == p_cookie->getsessionprop_callback)
        nav_status = NAV_STATUS_NOT_OK;

    return nav_status;
}
static NAV_API_STATUS NAV_PLAYLIST_DecodeResponseHandle(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_USER_COOKIE user_cookie = (NAV_USER_COOKIE)(p_resp_hdlr->p_callback_param->cookie);

    NAV_LOG_DECLARE_FUNCTION("NAV_PLAYLIST_DecodeResponseHandle");

    nav_status = NAV_BROWSEMGR_DecodePlaylistHdl((NAV_UBYTE)user_cookie, (&(p_resp_hdlr->p_cookie)));
    if(NAV_STATUS_OK == nav_status)
        nav_status = NAV_PLAYLIST_ValidateCookieParam(p_resp_hdlr->p_cookie);
    else
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Playlist Decoding using Handle failed..."));

    return nav_status;
}

static NAV_BOOL NAV_PLAYLIST_IsStatusUpdateRequired(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr)
{
    NAV_BOOL ret_status = NAV_FALSE;
    NAV_WRAPPER_ACTION_RESPONSE *p_event = (NAV_WRAPPER_ACTION_RESPONSE *) (p_resp_hdlr->p_callback_param->event);

    NAV_LOG_DECLARE_FUNCTION("NAV_PLAYLIST_IsStatusUpdateRequired");

    if(NAV_EC_SUCCESS != p_event->error_code)
        ret_status = NAV_TRUE;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Error Code:%d", p_event->error_code));
    return ret_status;
}

static NAV_API_STATUS NAV_PLAYLIST_UpdateErrorStatus(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr)
{
    NAV_PLYALIST_CALLBACK_DATA * p_response = NULL;
    NAV_PLYALIST_PARAMETERS *playlist_params = NULL;

    /*Copy response status at Application memory area*/
    playlist_params = (NAV_PLYALIST_PARAMETERS *)p_resp_hdlr->p_cookie->properties->data.aggr_data.data;
    p_response = (NAV_PLYALIST_CALLBACK_DATA *)playlist_params->application_mem.allocated_memory;
    p_resp_hdlr->p_cookie->properties->status = NAV_QUERY_STATUS_NOT_OK;
    p_response->total_count = 0;
    p_response->index_of_file = 0;

    (void) p_resp_hdlr->p_cookie->getsessionprop_callback(NAV_SESSION_TYPE_BROWSE_SESSION,
                                                          p_resp_hdlr->p_cookie->session_handle,
                                                          p_resp_hdlr->p_cookie->properties,
                                                          NAV_PLAYLIST_TOTAL_PARAM_REQUEST);

    NAV_BROWSEMGR_RemoveSimlPlaylistSession(p_resp_hdlr->p_cookie->index);

    return NAV_STATUS_NOT_OK; /*Return Error Status*/
}

static NAV_API_STATUS NAV_PLAYLIST_ProcessResponseStatus(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    if(NAV_TRUE == NAV_PLAYLIST_IsStatusUpdateRequired(p_resp_hdlr))
        nav_status = NAV_PLAYLIST_UpdateErrorStatus(p_resp_hdlr);
    return nav_status;
}


static NAV_API_STATUS NAV_PLAYLIST_ProcessResponseData(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr)
{
    NAV_SOAP_ParseRequested_Metadata(p_resp_hdlr, UPNP_TOTAL_MATCHES_STR);
    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_PLAYLIST_FillResponseHdlr(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr,void* pHandler_param)
{
    p_resp_hdlr->p_callback_param = (NAV_BROWSE_UPNP_CALLBACK_PARAM *)pHandler_param;
    p_resp_hdlr->p_cookie = NULL;
    return NAV_STATUS_OK;
}

static void NAV_PLAYLIST_DestroyEventParam(NAV_WRAPPER_ACTION_RESPONSE *p_event)
{
    if(NULL != p_event->ActionResult)
        SYSTEMUTIL_XML_Document_free(p_event->ActionResult);

    NAV_PORT_free(p_event);
}

static NAV_API_STATUS NAV_PLAYLIST_DestroyResponseParam(NAV_PLAYLIST_RESP_HDLR * p_resp_hdlr)
{
    NAV_WRAPPER_ACTION_RESPONSE *p_event = (NAV_WRAPPER_ACTION_RESPONSE *) (p_resp_hdlr->p_callback_param->event);

    if(NULL != p_event)
        NAV_PLAYLIST_DestroyEventParam(p_event);

    if(NULL != p_resp_hdlr->p_callback_param)
        NAV_PORT_free(p_resp_hdlr->p_callback_param);

    return NAV_STATUS_OK;
}

NAV_API_STATUS NAV_SOAP_Playlist_ProcessUpnpResponse(NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_PLAYLIST_RESP_HDLR playlist_resp_hdlr;
    NAV_UBYTE l_index = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_Playlist_ProcessUpnpResponse");

    payload_type = payload_type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/

    nav_status = NAV_PLAYLIST_FillResponseHdlr(&playlist_resp_hdlr, pHandler_param);

    while((NAV_FP_PlaylistResponseHdlr[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_PlaylistResponseHdlr[l_index](&playlist_resp_hdlr);
        l_index++;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d", nav_status));
    return nav_status;
}



