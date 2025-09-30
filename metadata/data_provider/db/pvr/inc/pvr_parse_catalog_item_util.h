/*****************************************************************************
*  Copyright (c) 2015  : CVTIPL
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CVTIPL Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Evolution PVR Metadata
*  Task/Module Name  : PVR
*  File Name         : pvr_parse_catalogitem_util.h
*  Author            : Raviteja K
*  Originated        : 27/03/2015
*
*  Description       : This file contains structure definations to parse PPSC booking catalog item response
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef PVR_PARSE_CATALOG_ITEM_UTIL_H_
#define PVR_PARSE_CATALOG_ITEM_UTIL_H_

/* Below defines are based on PPSC 3254 API specification */
#define JSON_CTLGITEM_PPSC_TYPE_LINEAR_RECORDING      "LINEAR-RECORDING"   /* String representating linear recording item type. */
#define JSON_CTLGITEM_PPSC_TYPE_REMINDER              "REMINDER"           /* String representating reminder item type. */
#define JSON_CTLGITEM_PPSC_TYPE_RECURRENCE            "RECURRENCE"         /* String representating recurrence item type. */
#define JSON_CTLGITEM_PPSC_TYPE_PDL                   "PDL"                /* String representating PDL item type. */

#define JSON_CTLGITEM_PPSC_BOOKING_TYPE_EVENT         "EVENT"              /* String representating Event based booking type. */
#define JSON_CTLGITEM_PPSC_BOOKING_TYPE_TIME          "TIME"               /* String representating Time based booking type. */

#define JSON_CTLGITEM_PPSC_RECURRENCE_SERIES         "SERIES"              /* String representating PPS Series recurrence. */

#define CONTENT_DETAIL_MAX_PARENTAL_RATINGS     5       /* Maximum array size for parental ratings of content details. */
#define CONTENT_DETAIL_MAX_GENRES               5       /* Maximum array size for genre of content details. */
#define CONTENT_DETAIL_MAX_AUDIO_LANGS          5       /* Maximum array size for audio languages of content details. */
#define CONTENT_DETAIL_MAX_SUBTITLE_LANGS       5       /* Maximum array size for audio languages of content details. */
#define CATALOG_ITEM_MAX_NOTIFICATION_HANDLES   5       /* Maximum array size for Catalog item notification handles. */
#define CONTENT_DETAIL_MAX_MEDIA_LIST           5       /* Maximum array size for Medialist item details.  */

/*Structure to fill service object*/
typedef struct _JSON_SERVICE_DETAILS_
{
    JSON_STRING_OBJECT  name;
    xint64_t            logical_channel_number;
} JSON_SERVICE_DETAILS;

/*Structure to fill parental rating object*/
typedef struct _JSON_PARENTAL_DETAILS_
{
    JSON_STRING_OBJECT  scheme;
    xint64_t            rating;
} JSON_PARENTAL_DETAILS;

/*Structure to fill media list object */
typedef struct _JSON_MEDIA_LIST_DETAILS_
{
    JSON_STRING_OBJECT  uri;
    JSON_STRING_OBJECT  media_type;
    JSON_STRING_OBJECT  mime_type;
    JPU_API_BOOLEAN     adult;
} JSON_MEDIA_LIST_DETAILS;

/*Structure to fill parental rating object*/
typedef struct _JSON_DRM_DETAILS_
{
    JPU_API_BOOLEAN         is_ippv;
    JPU_API_BOOLEAN         is_oppv;
    JPU_API_BOOLEAN         is_subscription;
    JPU_API_BOOLEAN         is_drmFree;
    JPU_API_BOOLEAN         isISU;
    JPU_API_BOOLEAN         has_fecm;
    JPU_API_BOOLEAN         is_bundle;
    xint64_t                last_offer_enddatetime;
    xint64_t                rental_duration;
    xint64_t                price;
    JSON_STRING_OBJECT      currency_symbol;
} JSON_DRM_DETAILS;

/*Structure to fill content object*/
typedef struct _JSON_CONTENT_DETAILS_
{
    JSON_STRING_OBJECT              genres[CONTENT_DETAIL_MAX_GENRES];
    JSON_STRING_OBJECT              audio_languages[CONTENT_DETAIL_MAX_AUDIO_LANGS];
    JSON_STRING_OBJECT              subtitle_languages[CONTENT_DETAIL_MAX_SUBTITLE_LANGS];
    JSON_MEDIA_LIST_DETAILS         media_list[CONTENT_DETAIL_MAX_MEDIA_LIST];
    JSON_PARENTAL_DETAILS           parental_details;
    JSON_DRM_DETAILS                drm;
    JSON_STRING_OBJECT              title;
    JSON_STRING_OBJECT              synopsis;
    JSON_STRING_OBJECT              video_format;
    JSON_STRING_OBJECT              aspect_ratio;
    JSON_STRING_OBJECT              long_synopsis;
    JSON_STRING_OBJECT              audio_type;
    JSON_STRING_OBJECT              channel_details;
    JSON_STRING_OBJECT              user_nibbles;
    JSON_STRING_OBJECT              id;
    JSON_STRING_OBJECT              type;
    JSON_STRING_OBJECT              instance_id;
    JSON_STRING_OBJECT              usage;
    JSON_STRING_OBJECT              source;
    xint64_t                        id_expiry;
    uint32_t                        num_genres;/*num of genres present.This property is not present in content response*/
    uint32_t                        num_audio_langs;/*num of audio languages present.This property is not present in content response*/
    uint32_t                        num_subtitle_langs;/*num of subtitle languages present.This property is not present in content response*/
    uint32_t                        num_media_list;
    xint64_t                        production_year;
    xint64_t                        star_rating;
    xint64_t                        event_id;
    JPU_API_BOOLEAN                 adult;
    JPU_API_BOOLEAN                 catch_up;
    JPU_API_BOOLEAN                 subtitles_HOH;    
} JSON_CONTENT_DETAILS;

/*Structure to fill viewed object*/
typedef struct _JSON_VIEWED_DETAILS_
{
    JSON_STRING_OBJECT      last_played;
    xint64_t                last_position;
} JSON_VIEWED_DETAILS;

/*Structure to fill catalog item object*/
typedef struct _JSON_CATALOG_ITEM_DETAILS_
{
    JSON_STRING_OBJECT      booking_type;
    JSON_STRING_OBJECT      title;
    JSON_STRING_OBJECT      content_id;
    JSON_STRING_OBJECT      start_time;
    JSON_STRING_OBJECT      channel_id;
    JSON_STRING_OBJECT      type;
    JSON_STRING_OBJECT      state;
    JSON_STRING_OBJECT      recurrence;
    JSON_STRING_OBJECT      uri;
    JSON_STRING_OBJECT      schedule_instance;
    JSON_STRING_OBJECT      booking_start_time;
    JSON_STRING_OBJECT      pvr;
    JSON_STRING_OBJECT      series_id;
    JSON_STRING_OBJECT      recording_id;
    JSON_STRING_OBJECT      content_play_uri;
    JSON_STRING_OBJECT      notificationHandles[CATALOG_ITEM_MAX_NOTIFICATION_HANDLES];
    JSON_STRING_OBJECT      duration;
    JSON_STRING_OBJECT      booking_duration;
    JSON_STRING_OBJECT      error_code;
    uint32_t                num_of_notification_handles;/*num of notification handles present.This property is not present in PPS response*/
    xint64_t                priority;
    xint64_t                size_on_disk;
    JPU_API_BOOLEAN         keep;
    JPU_API_BOOLEAN         lock;
    JPU_API_BOOLEAN         playable;
    JPU_API_BOOLEAN         partial_content;
    JPU_API_BOOLEAN         booking_pending;
    JSON_CONTENT_DETAILS    content;
    JSON_SERVICE_DETAILS    channel;
    JSON_VIEWED_DETAILS     viewed;
} JSON_CATALOG_ITEM_DETAILS;

/******************************************************************************
*  Function Name : JSON_PARSE_FillCatalogItem
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in/out]base_object - Pointer to object structure which needs to be filled
*                 [in]object_index - Object index
*                 [in]Key - key of the JSON element to be read
*                 [in]Value_type -Type of the JSON element value
*                 [in/out]Vvalue- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_PARSE_FillCatalogItem(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value);

/******************************************************************************
*  Function Name : JSON_PARSE_GetEventReference
******************************************************************************/
/*!
*  \brief         Get DVB event quadruplet from PPS catalog item.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Reference to Catalog Item details.
*                 [out]p_event_ref- event referance.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_PARSE_GetEventReference(
                        uint8_t                                *json,
                        JSON_CATALOG_ITEM_DETAILS              *catalogItem,
                        DVB_EVENT_REF                          *p_event_ref);

#endif

