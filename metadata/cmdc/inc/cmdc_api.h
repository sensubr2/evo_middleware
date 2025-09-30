/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_API_H
#define _CMDC_API_H

#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"
#include "cmdc_api_common.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
    @addtogroup  CMDC

    @par Overview
    A library to handle Content Metadata request and response.


    @par Usage
    Ensure that you call CMDC_API_Init() before any of the other methods in this interface.
    CMDC_RegisterClientComponent() needs to be called by each client to register themselves with
    CMDC client before making any CMDC request
 * @{
 */

#define CMDC_API_CONTENT_COUNT_INVALID                      65535U          /*!< @brief Macro to flag invalidity for Count */
#define CMDC_API_CONTENT_SKIP_INDEX_INVALID                 0U              /*!< @brief Macro to flag invalidity for skip count */
#define CMDC_API_PARENTAL_RATING_INVALID                    -1              /*!< @brief Macro to flag invalidity for parental rating */

#define CMDC_API_CONTENT_STAR_RATING_INVALID                0U              /*!< @brief Macro to flag invalidity for star rating */
#define CMDC_CLASSIFICATION_HIERARCHY_EXPANDED_INVALID      -1              /*!< @brief Macro to flag invalidity for classification hierarchy expand param */
#define CMDC_API_CONTENT_DURATION_INVALID                   SYSTEMTIME_TIMEDATE_INVALID              /*!< @brief Macro to flag invalidity for content duration */
#define CMDC_API_PROPOSAL_AVAILABILITY_END_INVALID          0U              /*!< @brief Macro to flag invalidity for Proposal availability end */
#define CMDC_API_PRODUCT_ENTITLEMENT_END_INVALID            0U              /*!< @brief Macro to flag invalidity for product entitlement end */
#define CMDC_API_CONTENT_END_AVAILABILITY_INVALID           SYSTEMTIME_TIMEDATE_INVALID              /*!< @brief Macro to flag invalidity for content availability end */
#define CMDC_API_CONTENT_START_AVAILABILITY_INVALID         0U              /*!< @brief Macro to flag invalidity for content start availability */
#define CMDC_API_BROADCAST_DATE_TIME_INVALID                SYSTEMTIME_TIMEDATE_INVALID              /*!< @brief Macro to flag invalidity for content broadcast date time */
#define CMDC_API_CONTENT_SERIES_NUMBER_INVALID              -1              /*!< @brief Macro to flag invalidity for series number */
#define CMDC_API_CONTENT_EPISODE_NUMBER_INVALID             -1              /*!< @brief Macro to flag invalidity for episode number */
#define CMDC_API_CONTENT_SEASON_NUMBER_INVALID              -1              /*!< @brief Macro to flag invalidity for episode number */

#define CMDC_API_CONTENT_SERIES_ID_NOT_SET                  -1              /*!< @brief Macro to flag series Id IS not set */
#define CMDC_API_PROPASAL_FINAL_PRICE_NOT_SET               -1              /*!< @brief Macro to flag final price is not set */
#define CMDC_API_PROPASAL_DISCOUNT_AMOUNT_NOT_SET           -1              /*!< @brief Macro to flag discount amount is not set */
#define CMDC_API_PROPASAL_DISCOUNT_PERCENTAGE_NOT_SET       -1              /*!< @brief Macro to flag discount percentage is not set */
#define CMDC_API_PRICE_NOT_SET                              -1              /*!< @brief Macro to flag price is not set */
#define CMDC_API_RENTAL_DURATION_NOT_SET                    SYSTEMTIME_TIMEDATE_INVALID              /*!< @brief Macro to flag rental duration is not set */
#define CMDC_API_CONTENT_STAR_RATING_NOT_SET                0U              /*!< @brief Macro to flag star rating is not set */

/** @brief Localization information structure
*/
typedef struct
{
    uint8_t     country;        /*!< @brief Country is an Integer [0..254]*/
    uint8_t     province;       /*!< @brief Province is an Integer [0..254]*/
    uint16_t    city;           /*!< @brief City is an Integer [0..65534]*/
    uint16_t    network_id;     /*!< @brief Network id is an Integer [0..65534]*/
    uint32_t    catalogue_id;   /*!< @brief CatalogueID id is an Integer [1..65534]. #CMDC_API_CATALOG_ID_UNDEFINED  is used  if catalogue_Id is not present*/
}CMDC_API_Localization_Info_t;


/***********************************************
************* CMDC Client API Resources**********
************************************************/

/** @brief Media type enum
*/
typedef enum
{
    CMDC_API_MEDIA_TYPE_UNDEF = -1,         /*!< @brief Undefined value */
    CMDC_API_MEDIA_TYPE_POSTER,             /*!< @brief Poster image type */
    CMDC_API_MEDIA_TYPE_TRAILER,            /*!< @brief Trailer type */
    CMDC_API_MEDIA_TYPE_BOX_COVER,          /*!< @brief Box Cover type */
    CMDC_API_MEDIA_TYPE_THUMBNAIL,          /*!< @brief Thumbnail type */
    CMDC_API_MEDIA_TYPE_LOGO,               /*!< @brief Logo type */
    CMDC_API_MEDIA_TYPE_TERMS,              /*!< @brief Terms and Conditions type */
    CMDC_API_MEDIA_TYPE_LAST                /*!< @brief Last value */
}CMDC_API_Media_Type_t;

/**  @brief Media Resource fields
*/
typedef struct
{
    SYSTEMSTRING_Handle     mediaUri;       /*!< @brief Media uri. */
    SYSTEMLOCATOR_Handle    trailer;        /*!< @brief valid only of mediaType= CMDC_API_MEDIA_TYPE_TRAILER. */
    CMDC_API_Media_Type_t   mediaType;      /*!< @brief Media classification type */
    SYSTEMSTRING_Handle     promoText;      /*!< @brief Media promotional text. */
    SYSTEMSTRING_Handle     mimeType;       /*!< @brief Media mime type. */
}CMDC_API_Media_t;

/**  @brief List of Media Resource fields
*/
typedef struct
{
    uint32_t         num_of_media;    /*!< @brief Number of media */
    CMDC_API_Media_t *media;          /*!< @brief media pointer */
}CMDC_API_Media_List_t;

/**  @brief Content Sort Types
*/
typedef enum
{
    CMDC_API_SORT_TYPE_UNDEF = -1,          /*!< @brief Undefined value */
    CMDC_API_SORT_TYPE_ALPHA,               /*!< @brief Sort based on alphabetic chars */
    CMDC_API_SORT_TYPE_BROADCASTDATETIME,   /*!< @brief Sort based on broadcast time */
    CMDC_API_SORT_TYPE_RELEVANCY,           /*!< @brief Sort based on relevancy */
    CMDC_API_SORT_TYPE_SEQ,                 /*!< @brief Sort based on sequence */
    CMDC_API_SORT_TYPE_LAST                 /*!< @brief Last value */
}CMDC_API_Sort_Type_t;

/**  @brief Content sort Direction
*/
typedef enum
{
    CMDC_API_DIRECTION_UNDEF = -1,          /*!< @brief Undefined value */
    CMDC_API_DIRECTION_FORWARD,             /*!< @brief Indicates the sort direction is forward. */
    CMDC_API_DIRECTION_BACKWARD,            /*!< @brief Indicates the sort direction is backward. */
    CMDC_API_DIRECTION_LAST                 /*!< @brief Last value */
}CMDC_API_Direction_t;

/**  @brief Different Classification types
*/
typedef enum
{
    CMDC_API_CLASSIFCATION_TYPE_UNDEF                   =   -1,      /*!< @brief Undefined value */
    CMDC_API_CLASSIFCATION_TYPE_GENRE                   =    1,      /*!< @brief Classification type genre */
    CMDC_API_CLASSIFCATION_TYPE_LABEL                   =    6,      /*!< @brief Classification type label */
    CMDC_API_CLASSIFCATION_TYPE_EDITORIALLY_CONTROLLED  =   10,      /*!< @brief Classification type editorially controlled */
    CMDC_API_CLASSIFCATION_TYPE_ASK_PARENT              =   14,      /*!< @brief Classification type ask parent */
    CMDC_API_CLASSIFCATION_TYPE_RECOMMENDATIONS         =   20,      /*!< @brief Classification type recommendations */
    CMDC_API_CLASSIFCATION_TYPE_BARKER                  =   21,      /*!< @brief Classification type barker */
    CMDC_API_CLASSIFCATION_TYPE_PROMOTIONS              =   22,      /*!< @brief Classification type promotions */
    CMDC_API_CLASSIFICATION_TYPE_LAST                   = 1000       /*!< @brief Last value */
}CMDC_API_Classification_Type_t;

/**  @brief Classification Root type
*/
typedef enum
{
    CMDC_API_CLASSIFICATION_ROOT_TYPE_UNDEF = -1,       /*!< @brief Undefined value */
    CMDC_API_CLASSIFICATION_ROOT_TYPE_STORE,            /*!< @brief Classification root type store */
    CMDC_API_CLASSIFICATION_ROOT_TYPE_POPULAR,          /*!< @brief Classification root type popular */
    CMDC_API_CLASSIFICATION_ROOT_TYPE_LAST              /*!< @brief Last value */
}CMDC_API_Classification_Root_Type_t;

/** @brief Query parameter Type
*/
typedef enum
{
    CMDC_API_QUERY_PARAM_TYPE_UNDEF = -1,               /*!< @brief Undefined value */
    CMDC_API_QUERY_PARAM_TYPE_FACET,                    /*!< @brief Indicates query parameter structu contians facets */
    CMDC_API_QUERY_PARAM_TYPE_LAST                      /*!< @brief Last value */
}CMDC_API_Query_Param_Type_t;

/** @brief Query parameter
*/
typedef struct
{
    CMDC_API_Query_Param_Type_t queryParamType;                 /*!< @brief indicates which member of the union is valid to use*/
    union
    {
        struct
        {
            uint32_t facetType;                                 /*!< @brief Combination of bitmasks #CMDC_API_CONTENT_FACET_SOURCE, #CMDC_API_CONTENT_FACET_CHANNEL, #CMDC_API_CONTENT_FACET_BROADCASTER, #CMDC_API_CONTENT_FACET_GENRE, #CMDC_API_CONTENT_FACET_PRICE, #CMDC_API_CONTENT_FACET_VIDEO_FORMAT, #CMDC_API_CONTENT_FACET_BROADCAST_DATETIME, #CMDC_API_CONTENT_FACET_AUDIO_LANGUAGE */
        }facet;                                                 /*!< @brief This is the unique instance of the this structure, which can give access to above members */
    }queryParam;                                                /*!< @brief This is the unique instance of the this union, which can give access to above members */
}CMDC_API_Query_Param_t;

/**  @brief Classification filter
*/
typedef struct
{
    SYSTEMSTRING_Handle        displayName;            /*!< @brief The display name is the string the box will display in the UI to apply the filter. The display name is language dependent. */
    CMDC_API_Query_Param_t     queryParameter;         /*!< @brief The query parameter is the parameter to use in the query to apply the filter. */
}CMDC_API_Classification_Filter_t;

/**  @brief Classification Object Resource fields
*/
typedef struct
{
    SYSTEMLOCATOR_Handle                    id;                         /*!< @brief Classification Id - TVA CRID. */
    CMDC_API_Classification_Type_t          type;                       /*!< @brief Classification type   */
    CMDC_API_Sort_Type_t                    sort;                       /*!< @brief Possible values are #CMDC_API_SORT_TYPE_ALPHA,#CMDC_API_SORT_TYPE_SEQ,#CMDC_API_SORT_TYPE_BROADCASTDATETIME. CMDC will set #CMDC_API_SORT_TYPE_UNDEF as default. */
    CMDC_API_Direction_t                    sortDirection;              /*!< @brief Indicates whether sort is done forward or backward */
    uint32_t                                num_of_filters;             /*!< @brief Total number of filters */
    CMDC_API_Classification_Filter_t        *filters;                   /*!< @brief Filters to apply to content queries within this classification.*/
    CMDC_API_Classification_Root_Type_t     rootType;                   /*!< @brief Identifies store and popular classification entry point. */
    SYSTEMSTRING_Handle                     name;                       /*!< @brief Classification name. */
    uint32_t                                num_of_barker_channels;     /*!< @brief Total number of barker channels */
    SYSTEMLOCATOR_Handle                    *barkerChannelList;         /*!< @brief Specifies the barker channel List. It is in the form of DVB triplet. */
    uint32_t                                numOfContents;              /*!< @brief Number of contents in the hierarchy of the classifications,CMDC client shall set it to 0 if server does not return any */
    SYSTEMSTRING_Handle                     description;                /*!< @brief Classification description - TVA group synopsis. */
    int8_t                                  parentalRating;             /*!< @brief Classification parental rating,CMDC client shall set it to #CMDC_API_PARENTAL_RATING_INVALID if server does not return any */
    SYSTEMLOCATOR_Handle                    parentClassificationId;     /*!< @brief Parent classification Id, not present if the classification is the root classification. */
    uint16_t                                num_of_media;               /*!< @brief Number of media */
    CMDC_API_Media_t                        *media;                     /*!< @brief Media pointer */
    CMDC_API_Boolean_Type_t                 leaf;                       /*!< @brief If Classification a leaf or not */
    CMDC_API_Boolean_Type_t                 adult;                      /*!< @brief Adult flag */
    CMDC_API_Boolean_Type_t                 hidden;                     /*!< @brief Flag to determine whether this classication should be dispalyed  */
    CMDC_API_Boolean_Type_t                 isDefault;                  /*!< @brief Flag to determine whether this classication is default peer classification */
}CMDC_API_Classification_t;

/**  @brief List of classification objects
*/
typedef struct
{
    uint32_t                  num_of_classifications;    /*!< @brief Number of classifications */
    CMDC_API_Classification_t *classifications;          /*!< @brief Pointer to classifications */
}CMDC_API_Classification_List_t;

/** @brief Expanded Classification Resource fields
*/
typedef struct _CMDC_API_Expanded_Classification_t
{
    CMDC_API_Classification_t                       classification;                     /*!< @brief An expanded classification */
    uint32_t                                        num_of_expanded_classifications;    /*!< @brief Number of valid expanded classification. */
    struct _CMDC_API_Expanded_Classification_t      *expanded_classifications;          /*!< @brief Array of expanded classifications. Valid only if number_of_expanded_classification > 0 and classification.And classification is not leaf*/
}CMDC_API_Expanded_Classification_t;

/** @brief Different content types */
typedef enum
{
    CMDC_API_CONTENT_TYPE_UNDEF = -1,           /*!< @brief Undefined value */
    CMDC_API_CONTENT_TYPE_INSTANCE,             /*!< @brief Content type is Instance */
    CMDC_API_CONTENT_TYPE_GROUP,                /*!< @brief Content type is Group */
    CMDC_API_CONTENT_TYPE_COLLAPSED_INSTANCE,   /*!< @brief Content type is Collapsed instance */
    CMDC_API_CONTENT_TYPE_LAST_VALUE            /*!< @brief Last value */
}CMDC_API_Content_Type_t;

/**  @brief Different Content source types
*/
typedef enum
{
    CMDC_API_CONTENT_SOURCE_UNDEF = -1,     /*!< @brief Undefined value */
    CMDC_API_CONTENT_SOURCE_VOD,            /*!< @brief Content source is VOD */
    CMDC_API_CONTENT_SOURCE_LTV,            /*!< @brief Content source is Local TV */
    CMDC_API_CONTENT_SOURCE_WIDGET,         /*!< @brief Content source is Wideget */
    CMDC_API_CONTENT_SOURCE_LAST_VALUE      /*!< @brief Last value */
}CMDC_API_Content_Source_Type_t;


/**  @brief Basic Content Resource fields
*/
typedef struct
{
    SYSTEMLOCATOR_Handle                id;                 /*!< @brief It Contains both the properties, Content id(TVA crid) and Content instance id(TVA imi). */
    xint64_t                            idExpiry;           /*!< @brief expiry date and time of content-id. Used in series-linking */
    CMDC_API_Content_Type_t             type;               /*!< @brief Content type if not avialble then #CMDC_API_CONTENT_TYPE_UNDEF is set */
    CMDC_API_Boolean_Type_t             adult;              /*!< @brief Adult flag */
    CMDC_API_Content_Source_Type_t      source;             /*!< @brief Content Source */
    SYSTEMLOCATOR_Handle                instanceId;         /*!< @brief Content instance id */
    int8_t                              parentalRating;     /*!< @brief Content parental rating. CMDC client shall set it to #CMDC_API_PARENTAL_RATING_INVALID if server does not return any */
    uint32_t                            num_of_media;       /*!< @brief Number of media */
    CMDC_API_Media_t                    *media;             /*!< @brief Media pointer */
}CMDC_API_Basic_Content_t;

/** @brief Different content group types */
typedef enum
{
    CMDC_API_CONTENT_GROUP_TYPE_UNDEF = -1,     /*!< @brief Undefined value */
    CMDC_API_CONTENT_GROUP_SHOW,                /*!< @brief Indicates this content belongs to group Show */
    CMDC_API_CONTENT_GROUP_SERIES,              /*!< @brief Indicates this content belongs to a Series */
    CMDC_API_CONTENT_GROUP_PRESENTATION,        /*!< @brief Indicates this content belongs to a group Presentaion */
    CMDC_API_CONTENT_GROUP_TYPE_LAST_VALUE      /*!< @brief Last value */
}CMDC_API_Content_Group_Type_t;

/** @brief Different content group categories */
typedef enum
{
    CMDC_API_CONTENT_GROUP_CATEGORY_UNDEF = -1,   /*!< @brief Undefined value */
    CMDC_API_CONTENT_GROUP_CATEGORY_PUSH,         /*!< @brief Indicates this content belongs to Push category */
    CMDC_API_CONTENT_GROUP_CATEGORY_PULL,         /*!< @brief Indicates this content belongs to a Pull category */
    CMDC_API_CONTENT_GROUP_CATEGORY_COLLECTION,   /*!< @brief Indicates this content belongs to a Collection category */
    CMDC_API_CONTENT_GROUP_CATEGORY_SERIES,       /*!< @brief Indicates this content belongs to a Series category */
    CMDC_API_CONTENT_GROUP_CATEGORY_LAST_VALUE    /*!< @brief Last value */
}CMDC_API_Content_Group_Category_t;

/** @brief Aspect ratios
*/
typedef enum
{
    CMDC_API_ASPECT_RATIO_UNDEF = -1,   /*!< @brief Undefined value */
    CMDC_API_ASPECT_RATIO_4_3,          /*!< @brief Indicates aspect ratio is 4:3 */
    CMDC_API_ASPECT_RATIO_16_9,         /*!< @brief Indicates aspect ratio is 16:9 */
    CMDC_API_ASPECT_RATIO_LAST          /*!< @brief Last value */
}CMDC_API_Aspect_Ratio_t;

/** @brief Audio types
*/
typedef enum
{
    CMDC_API_AUDIO_TYPE_UNDEF = -1,         /*!< @brief Undefined value */
    CMDC_API_AUDIO_TYPE_NO_SOUND,           /*!< @brief Indicates audio has No sound */
    CMDC_API_AUDIO_TYPE_MONO,               /*!< @brief Indicates audio type is Mono */
    CMDC_API_AUDIO_TYPE_STEREO,             /*!< @brief Indicates audio type is Stereo */
    CMDC_API_AUDIO_TYPE_SURROUND,           /*!< @brief Indicates audio type is Surround */
    CMDC_API_AUDIO_TYPE_DOLBY_DIGITAL,      /*!< @brief Indicates audio type is Dolby digital */
    CMDC_API_AUDIO_TYPE_DOLBY_PROLOGIC,     /*!< @brief Indicates audio type is Prologic */
    CMDC_API_AUDIO_TYPE_MOVIE_THEATRE,      /*!< @brief Indicates audio type is Movie theatre */
    CMDC_API_AUDIO_TYPE_DOLBY_DIGITAL_PLUS, /*!< @brief Indicates audio type is Dolby digital Plus */
    CMDC_API_AUDIO_TYPE_LAST                /*!< @brief Last value */
}CMDC_API_Audio_Type_t;

/**  @brief Different Content filter video format types
*/
typedef enum
{
    CMDC_API_CONTENT_VIDEO_FORMAT_UNDEF = -1,       /*!< @brief Undefined value */
    CMDC_API_CONTENT_VIDEO_FORMAT_SD,               /*!< @brief Indicates Video is in SD format */
    CMDC_API_CONTENT_VIDEO_FORMAT_HD,               /*!< @brief Indicates Video is in HD format */
    CMDC_API_CONTENT_VIDEO_FORMAT_3D,               /*!< @brief Indicates Video is in 3D format */
    CMDC_API_CONTENT_VIDEO_FORMAT_LAST_VALUE        /*!< @brief Last value */
}CMDC_API_Content_Video_Format_Type_t;

/** @brief Copy protection types
*/
typedef enum
{
    CMDC_API_COPY_PROTECTION_TYPE_UNDEF = -1,       /*!< @brief Undefined value */
    CMDC_API_COPY_PROTECTION_TYPE_COPY_FREELY,      /*!< @brief Indicates Content can be copied freely */
    CMDC_API_COPY_PROTECTION_TYPE_COPY_NOMORE,      /*!< @brief Indicates Content can't be copied anymore */
    CMDC_API_COPY_PROTECTION_TYPE_COPY_ONCE,        /*!< @brief Indicates Content can be copied once */
    CMDC_API_COPY_PROTECTION_TYPE_COPY_NEVER,       /*!< @brief Indicates Content never be copied */
    CMDC_API_COPY_PROTECTION_TYPE_LAST              /*!< @brief Last value */
}CMDC_API_Copy_Protection_Type_t;


/** @brief service record-control types
*/
#define CMDC_API_SERVICE_RECORD_CONTROL_AVONLY      (1U)                                    /*!< @brief Indicates Service Record control AV only */
#define CMDC_API_SERVICE_RECORD_CONTROL_BOOKINGONLY (2U)                                    /*!< @brief Indicates Service Record Booking only */
#define CMDC_API_SERVICE_RECORD_CONTROL_ALL         (4U)                                    /*!< @brief Indicates Service Record All */
#define CMDC_API_SERVICE_RECORD_CONTROL_NORECORDING (8U)                                    /*!< @brief Indicates Service Record no Recording */
#define CMDC_API_SERVICE_RECORD_CONTROL_DEFAULT     CMDC_API_SERVICE_RECORD_CONTROL_ALL     /*!< @brief Indicates Service Record default */

/** @brief controls how events on a service are recorded
*/
typedef uint32_t CMDC_API_Service_Record_Control_t;


/** @brief service replay-control types
*/
#define CMDC_API_SERVICE_REPLAY_CONTROL_STARTBOTH (1U)                                      /*!< @brief Indicates Service Replay control start both */
#define CMDC_API_SERVICE_REPLAY_CONTROL_AVFIRST   (2U)                                      /*!< @brief Indicates Service Replay control AV First */
#define CMDC_API_SERVICE_REPLAY_CONTROL_ITVFIRST  (4U)                                      /*!< @brief Indicates Service Replay control Itv First */
#define CMDC_API_SERVICE_REPLAY_CONTROL_DEFAULT   CMDC_API_SERVICE_REPLAY_CONTROL_STARTBOTH /*!< @brief Indicates Service Replay control Default */

/** @brief controls the playback of recorded events
*/
typedef uint32_t CMDC_API_Service_Replay_Control_t;


/** @brief restart-types for ABR services
*/
#define CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_UNDEF   (0U)             /*!< @brief Indicates Service ABR delivery type Restart */
#define CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_EVENT   (1U)             /*!< @brief Indicates Service ABR delivery type Event */
#define CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_WINDOW  (2U)             /*!< @brief Indicates Service ABR delivery type window */

/** @brief restart-tv capability of ABR delivered services
*/
typedef uint32_t CMDC_API_Service_AbrNdsDelivery_RestartType_t;


/** @brief Credit types
*/
typedef enum
{
    CMDC_API_CREDIT_TYPE_UNDEF = -1,        /*!< @brief Undefined value */
    CMDC_API_CREDIT_TYPE_ACTOR,             /*!< @brief Indicates Credits type is Actor */
    CMDC_API_CREDIT_TYPE_DIRECTOR,          /*!< @brief Indicates Credits type is Director */
    CMDC_API_CREDIT_TYPE_LAST               /*!< @brief Last value */
}CMDC_API_Credit_Type_t;

/**  @brief Credit Resource fields
*/
typedef struct
{
    CMDC_API_Credit_Type_t      creditClassification;         /*!< @brief Credit type ("actor"/"director") */
    SYSTEMSTRING_Handle         personTitle;                  /*!< @brief Credit person title. */
    SYSTEMSTRING_Handle         personGivenName;              /*!< @brief Credit person given name. */
    SYSTEMSTRING_Handle         personFamilyName;             /*!< @brief Credit person family name. */
    SYSTEMSTRING_Handle         organisationName;             /*!< @brief Credit Organisation name */
    CMDC_API_Media_List_t       creditMediaList;              /*!< @brief List of Credit Media URI */
}CMDC_API_Credit_t;

/** @brief Trigger Resource fields
*/
typedef struct
{
    SYSTEMSTRING_Handle         name;           /*!< @brief Trigger name. */
    CMDC_API_Boolean_Type_t     threshold;      /*!< @brief Will the triggering proposal reach the proposal threshold? */
}CMDC_API_Trigger_t;

/** @brief Proposal Condition types */
typedef enum
{
  CMDC_API_PROPOSAL_CONDITION_TYPE_UNDEF,       /*!< @brief Undefined value */
  CMDC_API_PROPOSAL_CONDITION_TYPE_BUNDLE,      /*!< @brief Indicates CMDC_API_Proposal_Condition_Instance_t union Contains Bundle Proposal condition */
  CMDC_API_PROPOSAL_CONDITION_TYPE_LAST         /*!< @brief Last value */
}CMDC_API_Proposal_Condition_type_t;

/** @brief Bundle Proposal Condition fields */
typedef struct
{
    xint64_t                    bundlePrice;            /*!< @brief Bundle price */
    SYSTEMLOCATOR_Handle        bundleProductId;        /*!< @brief Bundle product id. */
    SYSTEMSTRING_Handle         bundleDescription;      /*!< @brief Bundle description. */
    SYSTEMSTRING_Handle         currencySymbol;         /*!< @brief Currency symbol for price. */
}CMDC_API_Bundle_Proposal_Condition_t;

/** @brief Different proposal condition instances*/
typedef union
{
    CMDC_API_Bundle_Proposal_Condition_t *bundlePropCondition;   /*!< Instance of bundle proposal condition */
}CMDC_API_Proposal_Condition_Instance_t;

/** @brief Proposal Condition fields */
typedef struct
{
    CMDC_API_Proposal_Condition_type_t      propConditionType;       /*!< Indicates the type of proposal condition present the below union. If None of the propsal condtions are present then this will be set to #CMDC_API_PROPOSAL_CONDITION_TYPE_UNDEF */
    CMDC_API_Proposal_Condition_Instance_t  propConditionInstance;   /*!< Instance of Union of diffrent propsal contions */
}CMDC_API_Proposal_Condition_t;

/**  @brief Proposal Resource fields
*/
typedef struct
{
    SYSTEMLOCATOR_Handle            id;                             /*!< @brief It contains both product id and proposal id*/
    SYSTEMSTRING_Handle             name;                           /*!< @brief Proposal name. */
    SYSTEMSTRING_Handle             currencySymbol;                 /*!< @brief Currency symbol for price. */
    CMDC_API_Boolean_Type_t         isDefault;                      /*!< @brief Is this the default proposal to display? */
    xint64_t                        finalPrice;                     /*!< @brief Product final price .if the final price is not present in the response then #CMDC_API_PROPASAL_FINAL_PRICE_NOT_SET */
    SYSTEMSTRING_Handle             graphicUrl;                     /*!< @brief Graphic to use to display the proposal. */
    SYSTEMSTRING_Handle             priceDescription;               /*!< @brief Price description to use to display the proposal. */
    xint64_t                        discountAmount;                 /*!< @brief Proposal discount as monetary amount.If not present in the server response #CMDC_API_PROPASAL_DISCOUNT_AMOUNT_NOT_SET  */
    xint64_t                        discountPercentage;             /*!< @brief Proposal discount as percentage.If not present in the server response #CMDC_API_PROPASAL_DISCOUNT_PERCENTAGE_NOT_SET  */
    CMDC_API_Proposal_Condition_t   proposalCondition;              /*!< @brief Condition (like a bundle condition) associated to this proposal.*/
    uint32_t                        numOfTriggerElements;           /*!< @brief Total number of triggers */
    CMDC_API_Trigger_t              *triggers;                      /*!< @brief Array of trigger object.*/
}CMDC_API_Proposal_t;

/** @brief Different product types */
typedef enum
{
    CMDC_API_PRODUCT_TYPE_UNDEF = -1,       /*!< @brief Undefined value */
    CMDC_API_PRODUCT_TYPE_FREE,             /*!< @brief Indicates Product type is Free */
    CMDC_API_PRODUCT_TYPE_SUBSCRIPTION,     /*!< @brief Indicates Product type is Subscription */
    CMDC_API_PRODUCT_TYPE_TRASACTIONAL,     /*!< @brief Indicates Product type is Transactional */
    CMDC_API_PRODUCT_TYPE_LAST_VALUE        /*!< @brief Last value */
}CMDC_API_Product_Type_t;

/**  @brief Product Resource fields
*/
typedef struct
{
    SYSTEMLOCATOR_Handle        id;                         /*!< @brief Product TVA group crid. */
    CMDC_API_Product_Type_t     type;                       /*!< @brief Product type #CMDC_API_PRODUCT_TYPE_FREE,#CMDC_API_PRODUCT_TYPE_SUBSCRIPTION,#CMDC_API_PRODUCT_TYPE_TRASACTIONAL. If there is no response from server for the type  then #CMDC_API_PRODUCT_TYPE_UNDEF will be set*/
    xint64_t                    price;                      /*!< @brief Product price. If price is not available then #CMDC_API_PRICE_NOT_SET will be assigned*/
    SYSTEMSTRING_Handle         name;                       /*!< @brief Product name. */
    SYSTEMSTRING_Handle         currencySymbol;             /*!< @brief Currency symbol for price. */
    CMDC_API_Boolean_Type_t     isDefaultProduct;           /*!< @brief Determines Editorially controlled default product or not*/
    CMDC_API_Boolean_Type_t     entitled;                   /*!< @brief Client is entitled to this product */
    SYSTEMSTRING_Handle         description;                /*!< @brief Description of the product. */
    SYSTEMTIME_TIMEDATE         rentalDuration;             /*!< @brief Product rental duration in seconds. Only present for product of type #CMDC_API_PRODUCT_TYPE_TRASACTIONAL. If rentaDuration is not set then #CMDC_API_RENTAL_DURATION_NOT_SET will be assigned */
    SYSTEMTIME_TIMEDATE         entitlementEnd;             /*!< @brief Product entitlemet end date time, CMDC client shall set it to #CMDC_API_PRODUCT_ENTITLEMENT_END_INVALID if server does not return any */
    uint32_t                    num_of_media;               /*!< @brief Number of media */
    CMDC_API_Media_t            *media;                     /*!< @brief Media pointer */
}CMDC_API_Product_t;

/**  @brief Default Product Resource fields
*/
typedef struct
{
    CMDC_API_Product_t          product;                    /*!< @brief Product instance */
    CMDC_API_Proposal_t         proposal;                   /*!< @brief Default proposal specific to the client. optional*/
}CMDC_API_Default_Product_t;

/**  @brief Detailed Product Resource fields
*/
typedef struct
{
    CMDC_API_Product_t          product;                    /*!< @brief Product instance */
    uint32_t                    num_of_proposals;           /*!< @brief Number of proposals */
    CMDC_API_Proposal_t         *proposals;                 /*!< @brief Pointer to proposal */
}CMDC_API_Detailed_Product_t;

/**  @brief NDS DRM Falgs
*/
typedef struct
{
    CMDC_API_Boolean_Type_t isIppv;            /*!< @brief Identifies content has an IPPV offer */
    CMDC_API_Boolean_Type_t isOppv;            /*!< @brief Identifies content has an OPPV offer */
    CMDC_API_Boolean_Type_t isSubscription;    /*!< @brief Identifies content has a subscription offer */
    CMDC_API_Boolean_Type_t isDrmFree;         /*!< @brief Identifies content is not encrypted and has no DRM associated with it */
    CMDC_API_Boolean_Type_t hasFecm;           /*!< @brief Identifies content has at least one FECM associated with it */
    xint64_t                price;             /*!< @brief List price of the offer */
    SYSTEMSTRING_Handle     currencySymbol;    /*!< @brief Currency symbol for price */
}CMDC_API_NdsDrmFlags_t;

/**  @brief Content Resource fields
*/
typedef struct
{
    CMDC_API_Basic_Content_t        basicContent;               /*!< @brief The instance of Basic content structure */
    SYSTEMSTRING_Handle             uri;                        /*!< @brief TVA onDemandProgram programURL for onDemand content. */
    SYSTEMSTRING_Handle             title;                      /*!< @brief TVA title. */
    int32_t                         score;                      /*!< @brief Relevancy score of this content when sorting by relevancy. */
    SYSTEMSTRING_Handle             genre;                      /*!< @brief DVB genre/subgenre associated to the content. */
    uint8_t                         userNibbles[2];             /*!< @brief Hexadecimal encoding of user nibbles */
    SYSTEMSTRING_Handle             locator;                    /*!< @brief Opaque string used to indicate position of this content in a response of a query supporting paging. */
    int32_t                         seriesId;                   /*!< @brief Seriesid. Only present if this content is a season of a show or an episode of a series. If not present the #CMDC_API_CONTENT_SERIES_ID_NOT_SET will be assigned. */
    SYSTEMLOCATOR_Handle            channel;                    /*!< @brief Channel associated to this content. */
    SYSTEMTIME_TIMEDATE             duration;                   /*!< @brief Duration in seconds of the content, shall be set to #CMDC_API_CONTENT_DURATION_INVALID if not received. */
    CMDC_API_Boolean_Type_t         mixSource;                  /*!< @brief The content of type collapse instances is collapsing multiple instances of different sources. Only present for a content of type #CMDC_API_CONTENT_TYPE_COLLAPSED_INSTANCE. */
    CMDC_API_Content_Group_Type_t   groupType;                  /*!< @brief Group type is set #CMDC_API_CONTENT_GROUP_TYPE_UNDEF if not available in the response. */
    SYSTEMSTRING_Handle             episodeTitle;               /*!< @brief Content episode title. */
    int32_t                         seasonNumber;               /*!< @brief Series season number.Only present if this content is a season of a show or series. sahll set to #CMDC_API_CONTENT_SEASON_NUMBER_INVALID if not received. */
    int32_t                         episodeNumber;              /*!< @brief Content episode number,shall set to #CMDC_API_CONTENT_EPISODE_NUMBER_INVALID if not received. */
    CMDC_API_Boolean_Type_t         mixContentId;               /*!< @brief The content of type collapse instances is collapsing multiple instances of different sources. Only present for a content of type #CMDC_API_CONTENT_TYPE_COLLAPSED_INSTANCE. */
    SYSTEMSTRING_Handle             channelLogoURL;             /*!< @brief Specifies the Channel Logo URL. */
    int32_t                         numOfMembers;               /*!< @brief Number of contents in this group content. */
    SYSTEMSTRING_Handle             collapsingLocator;          /*!< @brief Opaque string used to reference the content of type "collaspedInstance" in a response of a query supporting collapsing. */
    SYSTEMTIME_TIMEDATE             broadcastDateTime;          /*!< @brief Broadcast start date time,shall set to #CMDC_API_BROADCAST_DATE_TIME_INVALID if not received. */
    SYSTEMSTRING_Handle             broadcasterLogoURL;         /*!< @brief Specifies the broadcaster Logo URL. */
    SYSTEMLOCATOR_Handle            parentGroupId;              /*!< @brief Group content id this content belongs to. */
    CMDC_API_Default_Product_t      defaultProduct;             /*!< @brief Present only when default product requested in query. */
    uint32_t                        num_of_products;            /*!< @brief Number of products. */
    CMDC_API_Detailed_Product_t     *products;                  /*!< @brief An array of detailed products Present only when all products requested in query */
    CMDC_API_Content_Group_Category_t   groupCategory;          /*!< @brief Group type is set #CMDC_API_CONTENT_GROUP_TYPE_UNDEF if not available in the response */
    uint32_t                        seriesExpiryTime;           /*!< @brief Expiry day and time of Series of above seriesId */
    CMDC_API_NdsDrmFlags_t          *nds_drm_flgs;              /*!< @brief contains the information about NDS DRM flags */
}CMDC_API_Content_t;

/**  @brief Web Key fields
*/
typedef struct
{
    SYSTEMSTRING_Handle key;               /*!< @brief key url. */
    SYSTEMSTRING_Handle sourceName;        /*!< @brief Name of the source / Name */
    SYSTEMSTRING_Handle sourceLogo;        /*!< @brief Source / Logo URI */
    SYSTEMSTRING_Handle sourceHomePage;    /*!< @brief Source / Home Page URI */
    SYSTEMSTRING_Handle uri;               /*!< @brief URI to access in the web */
}CMDC_API_WebKey_t;

/**  @brief List of Web Key fields
*/
typedef struct
{
    uint32_t          num_of_webKey;    /*!< @brief Number of webkey objects */
    CMDC_API_WebKey_t *webKey_list;     /*!< @brief web-key pointer */
}CMDC_API_WebKey_List_t;

/**  @brief Detailed Content Resource fields
*/
typedef struct cmdc_api_detailed_content_t
{
    CMDC_API_Content_t                      content;                    /*!< @brief Content object */
    CMDC_API_Boolean_Type_t                 hdcp;                       /*!< @brief HD copy protection flag */
    SYSTEMSTRING_Handle                     synopsis;                   /*!< @brief Content synopsis TVA synopsis. */
    uint8_t                                 starRating;                 /*!< @brief Content provide star rating. #CMDC_API_CONTENT_STAR_RATING_NOT_SET will be assigned if the server as not set this value */
    CMDC_API_Audio_Type_t                   audioType;                  /*!< @brief Audio type */
    CMDC_API_Boolean_Type_t                 macrovision;                /*!< @brief Content macrovision flag */
    CMDC_API_Aspect_Ratio_t                 aspectRatio;                /*!< @brief Aspect ratio */
    CMDC_API_Content_Video_Format_Type_t    videoFormat;                /*!< @brief Video format */
    SYSTEMSTRING_Handle                     broadcaster;                /*!< @brief Content Broadcaster */
    SYSTEMTIME_TIMEDATE                     endAvailability;            /*!< @brief For content instance of source #CMDC_API_CONTENT_SOURCE_LTV, this carry the end of event date time. For content instance of source CMDC_API_CONTENT_SOURCE_VOD or #CMDC_API_CONTENT_SOURCE_WIDGET, this carry the end of purchase date time, shall set to #CMDC_API_CONTENT_END_AVAILABILITY_INVALID if not received */
    CMDC_API_Copy_Protection_Type_t         copyProtection;             /*!< @brief Content copy protection */
    int32_t                                 productionYear;             /*!< @brief Year of release */
    uint32_t                                num_of_audio_langs;         /*!< @brief Number of audio languages */
    SYSTEMSTRING_Handle                     *audioLangList;             /*!< @brief Array of audio languages */
    CMDC_API_Boolean_Type_t                 audioDescription;           /*!< @brief Content audio description flag */
    uint32_t                                num_of_subtitle_langs;      /*!< @brief Number of subtitle languages */
    SYSTEMSTRING_Handle                     *subtitleLangList;          /*!< @brief An array of subtitle lannguages */
    SYSTEMSTRING_Handle                     productionLocation;         /*!< @brief Country of Production */
    uint32_t                                num_of_credits;             /*!< @brief Number of credits */
    CMDC_API_Credit_t                       *credits;                   /*!< @brief An array of credits */
    CMDC_API_Classification_List_t          classificationList;         /*!< @brief List of classification */
    SYSTEMSTRING_Handle                     marketingMessage;           /*!< @brief Marketing Message */
    CMDC_API_Media_List_t                   relatedMaterialList;        /*!< @brief List of related material */
    SYSTEMSTRING_Handle                     shortSynopsis;              /*!< @brief Short form of Content synopsis. */
    SYSTEMSTRING_Handle                     longSynopsis;               /*!< @brief Long form of Content synopsis. */
    CMDC_API_WebKey_List_t                  webKeyList;                 /*!< @brief List of webkey */
    uint32_t                                num_of_keywords;            /*!< @brief Number of Keywords */
    SYSTEMSTRING_Handle                     *keywordList;               /*!< @brief List of Keywords */
    uint32_t                                num_of_awards;              /*!< @brief Number of Awards */
    SYSTEMSTRING_Handle                     *awardList;                 /*!< @brief List of Awards */
    uint32_t                                num_of_critic_reviews;      /*!< @brief Number of Critics reviews */
    SYSTEMSTRING_Handle                     *criticReviewList;          /*!< @brief List of Critic Reviews */
    CMDC_API_Boolean_Type_t                 isCatchup;                  /*!< @brief Flag indicates this event is Catchup event or not. ONLY applicable for vod/pdl. */
    struct cmdc_api_detailed_content_t      *parentDetailedContent;     /*!< @brief The instance of parent content */
}CMDC_API_Detailed_Content_t;

/***********************************************
************* CMDC Client API Requests**********
************************************************/

/**  @brief Handling of Optional Request Fields
     Client needs to make sure that if any optional field is not used,it should be set with following values
     Type                               Value
     SYSTEMLANG_ISO639                  SYSTEMLANG_NONE
     SYSTEMLOCATOR_Handle               SYSTEMLOCATOR_NULL_HANDLE
     Integer                            See corresponding fields in the structure
     boolean                            CMDC_API_BOOLEAN_FALSE
     SYSTEMSTRING_Handle                SYSTEMSTRING_NULL_HANDLE
     Array                              num_of_* field should be set to 0
     Enum                               *_UNDEF
*/

/**  @brief Classification Detail request field
*/
typedef struct
{
    uint32_t                    num_of_classificationIds;   /*!< @brief Number of classifications */
    SYSTEMLOCATOR_Handle        *classificationIdList;      /*!< @brief List of classification ids ,TVA group CRID. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639           lang;                       /*!< @brief 3 letters lang code optional field */
    CMDC_API_Boolean_Type_t     setRegionId;                /*!< @brief Indicates whether regionId is to be set for the request or not, Region Id is used to filter barkerURLs returned. Set to #CMDC_API_BOOLEAN_TRUE by default */
}CMDC_API_Classification_Detail_Request_t;

/**  @brief Classification Hierarchy request field
*/
typedef struct
{
    SYSTEMLOCATOR_Handle            parentClassificationId;     /*!< @brief Parent classification id,TVA group CRID.If not present, will return all the root classification. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639               lang;                       /*!< @brief 3 letters lang code optional field */
    CMDC_API_Boolean_Type_t         adult;                      /*!< @brief Filter classification on their adult flag. If not present, no filtering occurs */
    int8_t                          parentalRating;             /*!< @brief Filter classification based on their parental rating. All classifications whose parental rating is greater than the specified parental rating will be filtered out. If not present, #CMDC_API_PARENTAL_RATING_INVALID should be set.*/
    int16_t                         expanded;                   /*!< @brief Number of level to expand the tree of classification.Default to #CMDC_CLASSIFICATION_HIERARCHY_EXPANDED_INVALID if not present */
    CMDC_API_Boolean_Type_t         setRegionId;                /*!< @brief Indicates whether regionId is to be set for the request or not, Region Id is used to filter barkerURLs returned. Set to #CMDC_API_BOOLEAN_TRUE by default*/
    CMDC_API_Boolean_Type_t         defaultFilter;              /*!< @brief Filter only default or barker classifications if used with expand =0. If not present, no filtering occurs */
}CMDC_API_Classification_Hierarchy_Request_t;

/** @brief Classification Search API linked to specifc Channel
*/
typedef struct
{
    SYSTEMLOCATOR_Handle           channel;                 /*!< @brief Channel on which classifications to be searched.A channel is represented by DVB triplet. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle.*/
    SYSTEMLANG_ISO639              lang;                    /*!< @brief 3 letters lang code optional field */
    CMDC_API_Boolean_Type_t        setRegionId;             /*!< @brief Indicates whether regionId is to be set for the request or not, Region Id is used to filter barkerURLs returned. Set to #CMDC_API_BOOLEAN_TRUE by default*/
}CMDC_API_Classification_Search_OnChannel_Request_t;

/** @brief Content Size
*/
typedef enum
{
    CMDC_API_CONTENT_SIZE_UNDEF = -1,       /*!< @brief Undefined value */
    CMDC_API_CONTENT_SIZE_BASIC,            /*!< @brief Indicates requesting for basic content or response contains basic content*/
    CMDC_API_CONTENT_SIZE_STANDARD,         /*!< @brief Indicates requesting for content or response contains content*/
    CMDC_API_CONTENT_SIZE_DETAILED,         /*!< @brief Indicates requesting for detailed content or response contains detailed content*/
    CMDC_API_CONTENT_SIZE_LAST              /*!< @brief Last value */
}CMDC_API_Content_Size_t;

/** @brief Products retrieval type
*/
typedef enum
{
    CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF = -1,     /*!< @brief Last value */
    CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT,        /*!< @brief Indicates requesting for only default product */
    CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL,            /*!< @brief Indicates requestin for all detailed products */
    CMDC_API_PRODUCT_RETRIEVEL_TYPE_LAST            /*!< @brief Last value */
}CMDC_API_Product_Retrieval_Type_t;

/**  @brief Content list property set
*/
typedef enum
{
 CMDC_API_PRODUCT_PROPERTY_SET_UNDEF = -1, /*!< @brief undef value */
 CMDC_API_PRODUCT_PROPERTY_SET_LISTING,    /*!< @brief Indicates   requesting listing property set */
 CMDC_API_PRODUCT_PROPERTY_SET_LAST        /*!< @brief Last value */
} CMDC_API_Product_Property_Set_t;

/**  @brief Content Detail request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                       profileId;                     /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint32_t                                  num_of_contentInstanceIds;     /*!< @brief Number of contents */
    SYSTEMLOCATOR_Handle                      *contentInstanceIdList;        /*!< @brief Array of Content instnace ids, each element contains content id(TVA crid) and Content instance id(TVA imi). It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639                         lang;                          /*!< @brief 3 letters lang code optional field */
    CMDC_API_Content_Size_t                   contentSize;                   /*!< @brief Indicates whether content or a detailed content to be returned*/
    CMDC_API_Product_Retrieval_Type_t         productRetrievalType;          /*!< @brief Indicates whether default product or all products within each content to be returned.If none of product data is returned set the param to #CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF. */
    SYSTEMLOCATOR_Handle                      defaultProductClassifId;       /*!< @brief Classification id to feed as input to the default product algorithm. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
}CMDC_API_Content_Detail_Request_t;

/**  @brief Content Delivery request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                       profileId;                   /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint32_t                                  num_of_contentInstanceIds;   /*!< @brief Number of contents */
    SYSTEMLOCATOR_Handle                      *contentInstanceIdList;      /*!< @brief Array of Content instnace ids, each element contains content id(TVA crid) and Content instance id(TVA imi). It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
}CMDC_API_Content_Delivery_Uri_Request_t;

/**  @brief Content Group Member request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                 profileId;                     /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLOCATOR_Handle                groupId;                       /*!< @brief Group content id this content belongs to. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639                   lang;                          /*!< @brief 3 letters lang code optional field */
    CMDC_API_Boolean_Type_t             setRegionId;                   /*!< @brief Indicates whether regionId is to be set for the request or not */
    CMDC_API_Content_Size_t             contentSize;                   /*!< @brief Indicates whether content or a detailed content to be returned*/
    CMDC_API_Product_Retrieval_Type_t   productRetrievalType;          /*!< @brief Indicates whether default product or all products within each content to be returned.If none of product data is returned set the param to #CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF. */
    SYSTEMLOCATOR_Handle                defaultProductClassifId;       /*!< @brief Classification id to feed as input to the default product algorithm. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMSTRING_Handle                 locator;                       /*!< @brief Returns contents from this content locator. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    CMDC_API_Direction_t                direction;                     /*!< @brief Determine the direction in which the contents are walked */
    uint8_t                             skipIndex;                     /*!< @brief Number of contents to skip before returning the first content ,if not used set it with #CMDC_API_CONTENT_SKIP_INDEX_INVALID */
    uint16_t                            count;                         /*!< @brief Number of contents to return(1 to 255),if not used set it with #CMDC_API_CONTENT_COUNT_INVALID. Client should provide a valid value instead of relying on server side default confugration */
    CMDC_API_Product_Property_Set_t                     productRetrievalPropertySet;        /*!< @brief Search for content with property set */
}CMDC_API_Content_Group_Member_Request_t;


/**  @brief Content Next Group Member request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                 profileId;                     /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLOCATOR_Handle                groupId;                       /*!< @brief Group content id this content belongs to. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    uint32_t                            memberNumber;                  /*!< @brief Represents the member number of the content. For a series/presentation this would be the series/presentation number. */
    SYSTEMLANG_ISO639                   lang;                          /*!< @brief 3 letters lang code optional field */
    CMDC_API_Boolean_Type_t             setRegionId;                   /*!< @brief Indicates whether regionId is to be set for the request or not */
    CMDC_API_Content_Size_t             contentSize;                   /*!< @brief Indicates whether content or a detailed content to be returned*/
    CMDC_API_Product_Retrieval_Type_t   productRetrievalType;          /*!< @brief Indicates whether default product or all products within each content to be returned.If none of product data is returned set the param to #CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF. */
    SYSTEMLOCATOR_Handle                defaultProductClassifId;       /*!< @brief Classification id to feed as input to the default product algorithm. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMSTRING_Handle                 locator;                       /*!< @brief Returns contents from this content locator. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    CMDC_API_Direction_t                direction;                     /*!< @brief Determine the direction in which the contents are walked */
    uint8_t                             skipIndex;                     /*!< @brief Number of contents to skip before returning the first content ,if not used set it with #CMDC_API_CONTENT_SKIP_INDEX_INVALID */
    uint16_t                            count;                         /*!< @brief Number of contents to return(1 to 255),if not used set it with #CMDC_API_CONTENT_COUNT_INVALID. Client should provide a valid value instead of relying on server side default confugration */
}CMDC_API_Content_Next_Group_Member_Request_t;

/** @brief facet values */
#define CMDC_API_CONTENT_FACET_UNDEF                  0U       /*!< @brief Undefined value */
#define CMDC_API_CONTENT_FACET_SOURCE                 1U       /*!< @brief Indicates Facet type is Source */
#define CMDC_API_CONTENT_FACET_CHANNEL                2U       /*!< @brief Indicates Facet type is Channel */
#define CMDC_API_CONTENT_FACET_BROADCASTER            4U       /*!< @brief Indicates Facet type is Broadcaster */
#define CMDC_API_CONTENT_FACET_GENRE                  8U       /*!< @brief Indicates Facet type is Genre */
#define CMDC_API_CONTENT_FACET_PRICE                 16U       /*!< @brief Indicates Facet type is Price */
#define CMDC_API_CONTENT_FACET_VIDEO_FORMAT          32U       /*!< @brief Indicates Facet type is Video format */
#define CMDC_API_CONTENT_FACET_BROADCAST_DATETIME    64U       /*!< @brief Indicates Facet type is Broadcast date time format */
#define CMDC_API_CONTENT_FACET_AUDIO_LANGUAGE        128U      /*!< @brief Indicates Facet type is Audio Language */
#define CMDC_API_CONTENT_FACET_ALL                   255U      /*!< @brief Indicates combination of all facets*/

/** @brief price filter enum values */
typedef enum
{
    CMDC_API_PRICE_FILTER_UNDEF = -1,       /*!< @brief Undefined value */
    CMDC_API_PRICE_FILTER_FREE,             /*!< @brief Indicates Price is Free */
    CMDC_API_PRICE_FILTER_PAY,              /*!< @brief Indicates Price is Pay */
    CMDC_API_PRICE_FILTER_LAST              /*!< @brief Last value */
}CMDC_API_Price_Filter_t;

/**  @brief Content filter broadcast date and time
*/
typedef struct
{
    SYSTEMTIME_TIMEDATE     startDateTime;    /*!< @brief broadcast start time. It is the number of seconds since Epoch*/
    SYSTEMTIME_TIMEDATE     endDateTime;      /*!< @brief broadcast end time. It is the number of seconds since Epoch*/
}CMDC_API_Content_Filter_BroadcastDateTime_Type_t, CMDC_API_Recommend_Window_Type_t; /*!< @brief Recommendation window*/

/**  @brief Different Content search field types
*/
#define CMDC_API_CONTENT_SEARCH_UNDEF       0U       /*!< @brief Undefined value */
#define CMDC_API_CONTENT_SEARCH_TITLE       1U       /*!< @brief Indicates search will also be on Title */
#define CMDC_API_CONTENT_SEARCH_CAST        2U       /*!< @brief Indicates search will also be on Cast */
#define CMDC_API_CONTENT_SEARCH_SYNOPSIS    4U       /*!< @brief Indicates search will also be on Syanopsis */
#define CMDC_API_CONTENT_SEARCH_ALL         7U       /*!< @brief Indicates Combiantion of all search fields */

/**  @brief Content search criterion
*/
typedef struct
{
    SYSTEMSTRING_Handle     searchString;      /*!< @brief The string to be searched */
    uint8_t                 searchFieldType;   /*!< @brief This indicates search should on title, cast, synopsis or combination of these */
}CMDC_API_Content_Search_Criterion_Type_t;

/**  @brief Content List & Search Filter parameters
*/
typedef struct
{
    SYSTEMLANG_ISO639                                   lang;                               /*!< @brief 3 letters lang code optional field */
    SYSTEMSTRING_Handle                                 collapsingLocator;                  /*!< @brief Returns instances of the collapsed instances content identified by this specific locator. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLOCATOR_Handle                                classificationId;                   /*!< @brief Classification id to filter on demand contents. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    CMDC_API_Boolean_Type_t                             setRegionId;                        /*!< @brief Indicates whether regionId is to be set for the request or not */
    CMDC_API_Boolean_Type_t                             adult;                              /*!< @brief Filter content based on their Adult flag */
    int8_t                                              parentalRating;                     /*!< @brief Filter classification based on their parental rating. All classifications whose parental rating is greater than the specified parental rating will be filtered out. If not present, #CMDC_API_PARENTAL_RATING_INVALID should be set.*/
    CMDC_API_Content_Source_Type_t                      source;                             /*!< @brief Filter contents based on their source */
    SYSTEMLOCATOR_Handle                                channel;                            /*!< @brief Filter on channel.Channel is represented as a dvb triplet: dvb://onid.tsid.sid.It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMSTRING_Handle                                 broadcaster;                        /*!< @brief Filter on broadcaster. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMSTRING_Handle                                 genre;                              /*!< @brief Filter on genre. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint8_t                                             starRating;                         /*!< @brief Filter content on their star rating.If not want to set the parameter #CMDC_API_CONTENT_STAR_RATING_INVALID.*/
    CMDC_API_Content_Video_Format_Type_t                videoFormat;                        /*!< @brief Contents based on their video format */
    uint32_t                                            num_of_broadcastDateTimes;          /*!< @brief The number of broadcast day and time */
    CMDC_API_Content_Filter_BroadcastDateTime_Type_t    *broadcastDateTimeArr;              /*!< @brief The list of broadcast day and time */
    CMDC_API_Price_Filter_t                             priceFilter;                        /*!< @brief Filters content based on their list price.*/

    /*The following 9 fields are needed to be filled
      only in case of Content search/List request*/
    uint32_t                                            facetType;                          /*!< @brief Combination of bitmasks #CMDC_API_CONTENT_FACET_SOURCE, #CMDC_API_CONTENT_FACET_CHANNEL, #CMDC_API_CONTENT_FACET_BROADCASTER, #CMDC_API_CONTENT_FACET_GENRE, #CMDC_API_CONTENT_FACET_PRICE, #CMDC_API_CONTENT_FACET_VIDEO_FORMAT, #CMDC_API_CONTENT_FACET_BROADCAST_DATETIME, #CMDC_API_CONTENT_FACET_AUDIO_LANGUAGE can be used. It Returns the number of facet types and the number of contents associated to each in the response. */
    uint32_t                                            num_of_facet_broadcastDateTimes;    /*!< @brief The number of broadcast day and time. This needs to be set when Facet type #CMDC_API_CONTENT_FACET_BROADCAST_DATETIME is set */
    CMDC_API_Content_Filter_BroadcastDateTime_Type_t    *facetBroadcastDateTimeArr;         /*!< @brief The list of broadcast day and time This needs to be set when Facet type #CMDC_API_CONTENT_FACET_BROADCAST_DATETIME is set */
    CMDC_API_Sort_Type_t                                sort;                               /*!< @brief Sort type ["alpha","time"] */
    SYSTEMSTRING_Handle                                 relevancyRules;                     /*!< @brief Relevancy rule Only if Sort type as #CMDC_API_SORT_TYPE_RELEVANCY Ex: source:ltv~location:titlecredits */
    CMDC_API_Content_Size_t                             contentSize;                        /*!< @brief Indicates whether content or a detailed content to be returned*/
    CMDC_API_Product_Retrieval_Type_t                   productRetrievalType;               /*!< @brief Indicates whether default product or all products within each content to be returned.If none of product data is returned set the param to #CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF. */
    SYSTEMLOCATOR_Handle                                defaultProductClassifId;            /*!< @brief Classification id to feed as input to the default product algorithm. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    CMDC_API_Content_Search_Criterion_Type_t            *searchCriterion;                   /*!< @brief Any word search on title, cast, synopsis or across all.*/


    SYSTEMSTRING_Handle                                 locator;                            /*!< @brief Returns contents from this content locator. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    CMDC_API_Direction_t                                direction;                          /*!< @brief Determine the direction in which the contents are walked */
    uint8_t                                             skipIndex;                          /*!< @brief Number of contents to skip before returning the first content, if not used set it with #CMDC_API_CONTENT_SKIP_INDEX_INVALID */
    uint16_t                                            count;                              /*!< @brief Number of contents to return(0 to 255), if not used set it with #CMDC_API_CONTENT_COUNT_INVALID A count of 0 can be used to only retrieve the response header (containing the total number of contents) and potentially the facet fields. */
    CMDC_API_Boolean_Type_t                             excludeGroups;                      /*!< @brief If set to true then Filters out (exclude) group content from results if set true. Else include group content in results. */
    SYSTEMLANG_ISO639                                   audioLang;                          /*!< @brief ISO-639-2 3 letters language code. */
    CMDC_API_Boolean_Type_t                             collapse;                           /*!< @brief Controls whether collapsing is applied to results. True means collapsing applied */
    CMDC_API_Product_Property_Set_t                     productRetrievalPropertySet;        /*!< @brief Search for content with property set */
}CMDC_API_Content_Filter_Parameters_t;

/**  @brief Content List request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                     profileId;          /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLOCATOR_Handle                    contentId;          /*!< @brief Content id to retrieve the instances for. The content id is the TVA crid. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    CMDC_API_Content_Filter_Parameters_t    filterParameters;   /*!< @brief Content filter parameters */
}CMDC_API_Content_List_Request_t;

/**  @brief Content Search request field
     DEPRECATED Use CMDC_API_Content_List_Request_t instead
*/
typedef struct
{
    SYSTEMSTRING_Handle                         profileId;          /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    CMDC_API_Content_Search_Criterion_Type_t    searchCriterion;    /*!< @brief Any word search on title, cast, synopsis or across all.*/
    CMDC_API_Content_Filter_Parameters_t        filterParameters;   /*!< @brief Content filter parameters */
}CMDC_API_Content_Search_Request_t;

/**  @brief Content Suggestion request field
*/
typedef struct
{
    CMDC_API_Content_Search_Criterion_Type_t    searchCriterion;    /*!< @brief Any word search on title, cast, synopsis or across all.*/
    CMDC_API_Content_Filter_Parameters_t        filterParameters;   /*!< @brief Content filter parameters */
}CMDC_API_Content_Suggestion_Request_t;

/**  @brief Content BookMark request field
*/
typedef struct
{
    SYSTEMSTRING_Handle     profileId;              /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLOCATOR_Handle    contentInstanceId;      /*!< @brief Content instance to retrieve the bookmark for. it contains both content id(TVA crid) and Content instance id(TVA imi). It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
}CMDC_API_Content_Bookmark_Request_t;

/** @brief Product Content List fields
*/
typedef struct
{
    SYSTEMSTRING_Handle         profileId;      /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLOCATOR_Handle        productId;      /*!< @brief Product Id to retrieve the content for. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639           lang;           /*!< @brief 3 letters lang code optional field */
    CMDC_API_Content_Size_t     contentSize;    /*!< @brief Indicates whether content or a detailed content to be returned*/
}CMDC_API_Product_Content_List_Request_t;

/**  @brief Recommended content Based on Preference request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                 profileId;                      /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint8_t                             clientType;                     /*!< @brief Client type indicating the context of the CPE for the recommendations */
    uint32_t                            num_of_windows;                 /*!< @brief Number of windows asscocaited in the request */
    CMDC_API_Recommend_Window_Type_t    *windows;                       /*!< @brief Time window to base recommended content on. This only applies to content of source #CMDC_API_CONTENT_SOURCE_LTV. */
    uint32_t                            num_of_classifIds;              /*!< @brief Total number of classification id */
    SYSTEMLOCATOR_Handle                *classificationIdList;          /*!< @brief Classification id list to filter on demand contents. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    uint32_t                            num_of_channels;                /*!< @brief Total number of channels */
    SYSTEMLOCATOR_Handle                *channelList;                   /*!< @brief Channels for which to retreive the recommendations. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639                   lang;                           /*!< @brief 3 letters lang code optional field */
    SYSTEMSTRING_Handle                 genre;                          /*!< @brief Filter on genre. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMSTRING_Handle                 broadcaster;                    /*!< @brief Filter on broadcaster. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    CMDC_API_Content_Size_t             contentSize;                    /*!< @brief Indicates whether content or a detailed content to be returned*/
    CMDC_API_Product_Retrieval_Type_t   productRetrievalType;           /*!< @brief Indicates whether default product or all products within each content to be returned.If none of product data is returned set the param to #CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF. */
    SYSTEMLOCATOR_Handle                defaultProductClassifId;        /*!< @brief Classification id to feed as input to the default product algorithm. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    uint16_t                            count;                          /*!< @brief Number of contents to return(1 to 255),if not used set it with #CMDC_API_CONTENT_COUNT_INVALID */
}CMDC_API_Recommend_Content_By_Preference_Request_t;

/**  @brief Channel and ContentId pair
*/
typedef struct
{
    SYSTEMLOCATOR_Handle    channel;                /*!< @brief The Channel is represented as a dvb triplet: dvb://onid.tsid.sid. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLOCATOR_Handle    contentId;              /*!< @brief The content id is the TVA crid. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
}CMDC_API_Channel_And_ContentId_Pair_t;

/**  @brief Source and ContentId pair
*/
typedef struct
{
    CMDC_API_Content_Source_Type_t          contentSource;  /*!< @brief Source of the content that is being rated Source of the content that is being rated, "VOD","LTV",WIDGET" */
    SYSTEMLOCATOR_Handle                    contentId;      /*!< @brief The content id is the TVA crid. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
}CMDC_API_Source_And_ContentId_Pair_t;

/**  @brief Recommended Content Based on Preference request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                             profileId;                      /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint8_t                                         clientType;                     /*!< @brief Client type indicating the context of the CPE for the recommendations */
    SYSTEMSTRING_Handle                             genre;                          /*!< @brief DVB genre/subgenre associated to the content. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint32_t                                        num_of_windows;                 /*!< @brief Number of windows asscocaited in the request */
    CMDC_API_Recommend_Window_Type_t                *windows;                       /*!< @brief Channels and time window to base recommended content on,channels,window format */
    uint32_t                                        num_of_channelAndContentId;     /*!< @brief Total number of channel and content id pairs */
    CMDC_API_Channel_And_ContentId_Pair_t           *channelAndContentIdList;       /*!< @brief Channel and Content id to base recommended contents on. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    uint32_t                                        num_of_sourceAndContentId;      /*!< @brief Total number of source and content id pairs */
    CMDC_API_Source_And_ContentId_Pair_t            *sourceAndContentIdList;        /*!< @brief Source and Content id to base recommended contents on.It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639                               lang;                           /*!< @brief 3 letters lang code optional field */
    CMDC_API_Content_Size_t                         contentSize;                    /*!< @brief Indicates whether content or a detailed content to be returned*/
    CMDC_API_Product_Retrieval_Type_t               productRetrievalType;           /*!< @brief Indicates whether default product or all products within each content to be returned.If none of product data is returned set the param to #CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF. */
    SYSTEMLOCATOR_Handle                            defaultProductClassifId;        /*!< @brief Classification id to feed as input to the default product algorithm. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    uint16_t                                        count;                          /*!< @brief Number of contents to return(1 to 255),if not used set it with #CMDC_API_CONTENT_COUNT_INVALID */
}CMDC_API_Recommend_Content_By_Context_Request_t;


/**  @brief Content rating request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                     profileId;      /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint8_t                                 clientType;     /*!< @brief Client type indicating the context of the CPE for the recommendations */
    SYSTEMLOCATOR_Handle                    contentId;      /*!< @brief The content id is the TVA group crid. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    CMDC_API_Content_Source_Type_t          contentSource;  /*!< @brief Source of the content that is being rated Source of the content that is being rated, "VOD","LTV",WIDGET" */
    uint8_t                                 rating;         /*!< @brief Rating 1-5 */
}CMDC_API_Content_Rating_Request_t;

/**  @brief Content rating post request field
*/
typedef struct
{
    SYSTEMLOCATOR_Handle                    contentId;      /*!< @brief The content id is the TVA group crid. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLOCATOR_Handle                    contentInstanceId;/*!< @brief Content Instance Id */
    SYSTEMSTRING_Handle                     clientId;      /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    CMDC_API_Content_Source_Type_t          contentSource;  /*!< @brief Source of the content that is being rated Source of the content that is being rated, "VOD","LTV",WIDGET" */
    SYSTEMSTRING_Handle                     panelId;      /*!< @brief panel Id non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint8_t                                 rating;         /*!< @brief Rating 1-5 */
    CMDC_API_Boolean_Type_t                 likeOrDislike;  /*!< @brief Controls whether like or dislike is applied to results. True means collapsing applied */
}CMDC_API_Content_Rating_Post_Request_t;

/**  @brief Redeem coupon request field
*/
typedef struct
{
    SYSTEMSTRING_Handle     profileId;               /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMSTRING_Handle     couponId;                /*!< @brief Coupon id to return. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
}CMDC_API_Redeem_Coupon_Request_t;

/**  @brief Bundle request/Promotion message request field
*/
typedef struct
{
    SYSTEMSTRING_Handle     profileId;               /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLANG_ISO639       lang;                    /*!< @brief 3 letters lang code optional field */
}CMDC_API_Bundle_Request_t, CMDC_API_Promotion_Message_Request_t; /*!< @brief Promotion message request*/

/**  @brief Get Message request field
*/
typedef struct
{
    SYSTEMSTRING_Handle         profileId;              /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint32_t                    num_of_classifIds;      /*!< @brief Total number of classif_Ids*/
    SYSTEMLOCATOR_Handle        *classificationIdList;  /*!< @brief Classification id for which the promotion Messages should be retrieved. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639           lang;                   /*!< @brief 3 letters lang code optional field */
}CMDC_API_Get_Message_Request_t;

/**  @brief Message Id field
*/
typedef struct
{
    SYSTEMSTRING_Handle     offerId;               /*!< @brief Message that has been clicked in the format offerId,communicationId. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMSTRING_Handle     communicationId;       /*!< @brief Message that has been clicked in the format offerId,communicationId. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
}CMDC_API_Message_Id_t;

/**  @brief Click Message request field
*/
typedef struct
{
    SYSTEMSTRING_Handle       profileId;        /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    CMDC_API_Message_Id_t     messageId;        /*!< @brief Message that has been clicked.*/
}CMDC_API_Click_Message_Request_t;

/**  @brief Product detail request field
*/
typedef struct
{
    SYSTEMSTRING_Handle     profileId;          /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint32_t                num_of_products;    /*!< @brief Total number of products */
    SYSTEMLOCATOR_Handle    *productIdList;     /*!< @brief List of product id to retrieve the detail for. The product id is the TVA group id. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639       lang;               /*!< @brief 3 letters lang code optional field */
}CMDC_API_Product_Detail_Request_t;

/**  @brief Content Product list request field
*/
typedef struct
{
    SYSTEMSTRING_Handle                     profileId;                      /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint32_t                                num_of_contents;                /*!< @brief Total number of channels */
    SYSTEMLOCATOR_Handle                    *contentInstanceIdList;         /*!< @brief Array of Content instance for which to retrieve the associated default product or products. Each element contains content id(TVA crid) and an OPTIONAL Content instance id(TVA imi). It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639                       lang;                           /*!< @brief 3 letters lang code optional field */
    CMDC_API_Product_Retrieval_Type_t       productRetrievalType;           /*!< @brief Indicates whether default product or all products within each content to be returned.If none of product data is returned set the param to #CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF. */
    SYSTEMLOCATOR_Handle                    defaultProductClassifId;        /*!< @brief Classification id to feed as input to the default product algorithm. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
}CMDC_API_Content_Product_List_Request_t;

/**  @brief Channel Product list request field
*/
typedef struct
{
    SYSTEMSTRING_Handle     profileId;          /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    uint32_t                num_of_channels;    /*!< @brief Total number of channels */
    SYSTEMLOCATOR_Handle    *channelList;       /*!< @brief List of channles. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    SYSTEMLANG_ISO639       lang;               /*!< @brief 3 letters lang code optional field */
}CMDC_API_Channel_Product_List_Request_t;

/**  @brief Purchase Product request field
*/
typedef struct
{
    SYSTEMSTRING_Handle         profileId;              /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLOCATOR_Handle        productProposalId;      /*!< @brief Product that is being purchased/reserved and optional proposal id to be set. It is the responsibility of the client/application to destroy the SYSTEMLOCATOR_Handle. */
    xint64_t                    price;                  /*!< @brief Product Price at which product to be reserved/purchased if not set it to CMDC_API_PRICE_NOT_SET*/
}CMDC_API_Purchase_Product_Request_t, CMDC_API_Reserve_Product_Request_t;  /*!< @brief Reserve product request*/

/**  @brief Purchased Product List request field
*/
typedef struct
{
    SYSTEMSTRING_Handle     profileId;          /*!< @brief profileId non-empty string. It is the responsibility of the client/application to destroy the SYSTEMSTRING_Handle. */
    SYSTEMLANG_ISO639       lang;               /*!< @brief 3 letters lang code optional field */
}CMDC_API_Purchased_Product_List_Request_t;

/**  @brief Classification API request field
*/
typedef struct
{
    CMDC_API_Retrieval_Type_t                               requestType;                    /*!< @brief Request type */
    union
    {
        CMDC_API_Classification_Detail_Request_t            classificationDetail;           /*!< @brief Classification Detail */
        CMDC_API_Classification_Hierarchy_Request_t         classificationHierarchy;        /*!< @brief Classification Hierarchy */
        CMDC_API_Classification_Search_OnChannel_Request_t  classificationSearchOnChannel;  /*!< @brief Search classification linked to the specified to the channel */
    }request_tag;                                                                           /*!< @brief This is the unique instance of the this union, which can give access to above members */
}CMDC_API_Classification_Request_t;

/**  @brief Content API request field
*/
typedef struct
{
    CMDC_API_Retrieval_Type_t                           requestType;                /*!< @brief Request type */
    union
    {
        CMDC_API_Content_Detail_Request_t               contentDetail;              /*!< @brief Content detail request*/
        CMDC_API_Content_Delivery_Uri_Request_t         contentDelivery;            /*!< @brief Content delivery Uri request */
        CMDC_API_Content_Group_Member_Request_t         contentGroupMember;         /*!< @brief Content Group member request*/
        CMDC_API_Content_Next_Group_Member_Request_t    contentNextGroupMember;     /*!< @brief Content Next Group member request*/
        CMDC_API_Content_List_Request_t                 contentList;                /*!< @brief Content list request*/
        CMDC_API_Content_Search_Request_t               contentSearch;              /*!< @brief Content search request*/
        CMDC_API_Content_Suggestion_Request_t           contentSuggestion;          /*!< @brief Content suggestion request*/
        CMDC_API_Content_Bookmark_Request_t             contentBookMark;            /*!< @brief Content bookmark request*/
        CMDC_API_Product_Content_List_Request_t         productContentList;         /*!< @brief Product content List request*/
    }request_tag;                                                                   /*!< @brief This is the unique instance of the this union, which can give access to above members */
    bool useRandom;                                                                 /*!< @brief Send request with random delay */
    uint32_t randomPeriod;                                                          /*!< @brief max random delay acceptable for this request */
}CMDC_API_Content_Request_t;

/**  @brief Popular search API request field
*/
typedef struct
{
    SYSTEMLANG_ISO639       lang;           /*!< @brief 3 letters lang code optional field If not used in the request need to set it to SYSTEMLANG_NONE */
    uint8_t                 count;          /*!< @brief Number of popular searches to return. Default to server side configuration if not present */
}CMDC_API_Popular_Search_Request_t;

/**  @brief Content Recommendation API request field
*/
typedef struct
{
    CMDC_API_Retrieval_Type_t                                   requestType;                     /*!< @brief Request type */
    union
    {
        CMDC_API_Recommend_Content_By_Preference_Request_t      contentRecommendedByPref;        /*!< @brief Content recommended based on preference request*/
        CMDC_API_Recommend_Content_By_Context_Request_t         contentRecommendedByContext;     /*!< @brief Content recommended based on context request*/
        CMDC_API_Content_Rating_Request_t                       rateContent;                     /*!< @brief Rate content request*/
        CMDC_API_Content_Rating_Post_Request_t                  ratePostContent;                 /*!< @brief Post Rate content request*/
    }request_tag;                                                                                /*!< @brief This is the unique instance of the this union, which can give access to above members */
}CMDC_API_Content_Recommendation_Request_t;

/**  @brief Promotion API request field
*/
typedef struct
{
    CMDC_API_Retrieval_Type_t               requestType;         /*!< @brief Request type */
    union
    {
        CMDC_API_Redeem_Coupon_Request_t     redeemCoupon;       /*!< @brief Redeem coupon request*/
        CMDC_API_Bundle_Request_t            bundleRequest;      /*!< @brief Bundle request */
        CMDC_API_Get_Message_Request_t       getMessage;         /*!< @brief Get Message request*/
        CMDC_API_Click_Message_Request_t     clickMessage;       /*!< @brief Click Message request*/
        CMDC_API_Promotion_Message_Request_t promotion;          /*!< @brief Promotion Message request*/
    }request_tag;                                                /*!< @brief This is the unique instance of the this union, which can give access to above members */
}CMDC_API_Promotion_Request_t;

/**  @brief Product API request field
*/
typedef struct
{
    CMDC_API_Retrieval_Type_t                       requestType;            /*!< @brief Request type */
    union
    {
        CMDC_API_Product_Detail_Request_t           productDetail;          /*!< @brief Product detail request */
        CMDC_API_Channel_Product_List_Request_t     channelProductList;     /*!< @brief Channel product list */
        CMDC_API_Content_Product_List_Request_t     contentProductList;     /*!< @brief Content product list */
        CMDC_API_Purchase_Product_Request_t         purchaseProduct;        /*!< @brief Purchase product */
        CMDC_API_Purchased_Product_List_Request_t   purchasedProductList;   /*!< @brief Purchased product */
        CMDC_API_Reserve_Product_Request_t          reserveProduct;         /*!< @brief Reserve Product */
    }request_tag;                                                           /*!< @brief This is the unique instance of the this union, which can give access to above members */
}CMDC_API_Product_Request_t;


/**  @brief type of CMDC service-list search types
*/
#define CMDC_API_SERVICE_SEARCH_TYPE_UNDEF               (0U)    /*!< @brief undefined value (no search criteria) */
#define CMDC_API_SERVICE_SEARCH_TYPE_SERVICE_NAME        (1U)    /*!< @brief search based on given service-name */
#define CMDC_API_SERVICE_SEARCH_TYPE_SERVICE_DESCRIPTION (2U)    /*!< @brief search based on service-description */

/**  @brief CMDC service-list search parameter types
*/
typedef struct
{
    uint32_t            searchType;            /*!< @brief Service search type */
    SYSTEMSTRING_Handle serviceName;           /*!< @brief service-name to search for */
    SYSTEMSTRING_Handle serviceDescription;    /*!< @brief Service-description to search for */
}CMDC_API_Service_Search_Parameters_t;

/**  @brief available CMDC service-list filter types
*/
#define CMDC_API_SERVICE_FILTER_TYPE_UNDEF          (0U)      /*!< @brief undefined value (no filter applied) */
#define CMDC_API_SERVICE_FILTER_TYPE_REGION         (1U)      /*!< @brief filter based on region passed */
#define CMDC_API_SERVICE_FILTER_TYPE_SERVICE_TYPE   (2U)      /*!< @brief filter based on service-type */
#define CMDC_API_SERVICE_FILTER_TYPE_GENRE          (4U)      /*!< @brief filter based on bouquet-id */

/**  @brief CMDC service-list filter parameters fields
*/
typedef struct
{
    uint32_t            filterType;     /*!< @brief type of filtering to be applied on service-list */
    SYSTEMSTRING_Handle serviceType;    /*!< @brief service type to filter for */
    SYSTEMSTRING_Handle genre;          /*!< @brief 2 Hex Characters; MSB represents genre, LSB represents sub-genre */
    SYSTEMSTRING_Handle region;         /*!< @brief Region ID: country~province~city~networkId */
                                        /*!< @brief country: byte, province: byte, city: short, networkId: short */
}CMDC_API_Service_Filter_Parameters_t;

/**  @brief available CMDC service-list sort-types
*/
#define CMDC_API_SERVICE_SORT_TYPE_UNDEF                  (0U)     /*!< @brief undefined value (no sorting applied) */
#define CMDC_API_SERVICE_SORT_TYPE_SERVICE_ALPHA          (1U)     /*!< @brief service-list sort by service-name */
#define CMDC_API_SERVICE_SORT_TYPE_SERVICE_ORDER          (2U)     /*!< @brief service-list sort by service-order */
#define CMDC_API_SERVICE_SORT_TYPE_SERVICE_NAME           (4U)     /*!< @brief service-list sort by service-name */
#define CMDC_API_SERVICE_SORT_TYPE_SERVICE_TYPE           (8U)     /*!< @brief service-list sort by service-type */
#define CMDC_API_SERVICE_SORT_TYPE_LOGICAL_CHANNEL_NUMBER (16U)    /*!< @brief service-list sort by LCN */

#define CMDC_MAX_NUMBER_SERVICES    (255U)    /*!< @brief Maximum number of services that can be returned in CMDC */

/**  @brief CMDC service-list sort parameters fields
*/
typedef struct
{
    uint32_t sortType;             /*!< @brief type of service-list sort needed */
    uint32_t alpha;                /*!< @brief sort direction (+/-) for sort type alpha */
    uint32_t name;                 /*!< @brief sort direction (+/-) for sort type name */
    uint32_t type;                 /*!< @brief sort direction (+/-) for sort type service-type */
    uint32_t logicalChannelNum;    /*!< @brief sort direction (+/-) for sort type LCN */
    uint32_t serviceOrder;         /*!< @brief sort direction (+/-) for sort type service-order */
}CMDC_API_Service_Sort_Parameters_t;


/**  @brief CMDC Service-list API request fields
 *   @Note: It is the responsbility of client/application to destroy the SYSTEM-STRING
 *   handles passed in the CMDC service-list request API.
*/
typedef struct
{
    SYSTEMLANG_ISO639                    lang;                       /*!< @brief ISO639, 3letter language code */
    uint32_t                             skipIndex;                  /*!< @brief Number of services to skip from given locator */
    uint32_t                             count;                      /*!< @brief Number of services to return */
    uint32_t                             numofServices;              /*!< @brief Number of service Ids in below list */
    SYSTEMSTRING_Handle                  *serviceIdList;             /*!< @brief List of CMDC Service Id's */
    SYSTEMSTRING_Handle                  resultLocator;              /*!< @brief Marker from which the results will be returned */
    CMDC_API_Service_Search_Parameters_t serviceSearchParameters;    /*!< @brief Service-list search parameters */
    CMDC_API_Service_Filter_Parameters_t serviceFilterParameters;    /*!< @brief Service-list filter parameters */
    CMDC_API_Service_Sort_Parameters_t   serviceSortParameters;      /*!< @brief Service-list sort parameters */
}CMDC_API_Service_Request_t;


/**  @brief type of CMDC schedule-list search types
*/
#define CMDC_API_SCHEDULE_SEARCH_TYPE_UNDEF               (0U)    /*!< @brief undefined value (no search criteria) */
#define CMDC_API_SCHEDULE_SEARCH_TYPE_SERVICE_NAME        (1U)    /*!< @brief search based on given service-name */
#define CMDC_API_SCHEDULE_SEARCH_TYPE_SERVICE_DESCRIPTION (2U)    /*!< @brief search based on given service-description */

/**  @brief type of CMDC schedule-list search parameter fields
*/
typedef struct
{
    uint32_t            searchType;     /*!< @brief schedule search type */
    SYSTEMSTRING_Handle name;           /*!< @brief schedule-name to search for */
    SYSTEMSTRING_Handle description;    /*!< @brief schedule-description to search for */
}CMDC_API_Schedule_Search_Parameters_t;

/**  @brief available CMDC schedule-list filter types
*/
#define CMDC_API_SCHEDULE_FILTER_TYPE_UNDEF  (0U)           /*!< @brief undefined value */
#define CMDC_API_SCHEDULE_FILTER_TYPE_REGION (1U)           /*!< @brief schedule filter type region */
#define CMDC_API_SCHEDULE_FILTER_TYPE_GROUID (2U)           /*!< @brief schedule filter type Group id */

/**  @brief CMDC schedule-list filter parameters fields
*/
typedef struct
{
    uint32_t            filterType;    /*!< @brief type of filtering to be applied on service-list */
    SYSTEMSTRING_Handle region;        /*!< @brief Region ID : country~province~city~networkId */
                                       /*!< @brief country: byte, province: byte, city: short, networkId: short */
    SYSTEMSTRING_Handle groupId;       /*!< @brief groupid  */
}CMDC_API_Schedule_Filter_Parameters_t;

/**  @brief available CMDC schedule-list sort-types
*/
#define CMDC_API_SCHEDULE_SORT_TYPE_UNDEF                  (0U)     /*!< @brief undefined value (no sorting applied) */
#define CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_ALPHA          (1U)     /*!< @brief schedule sort by service-name */
#define CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_ORDER          (2U)     /*!< @brief schedule sort by service-order */
#define CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_NAME           (4U)     /*!< @brief schedule sort by service-name */
#define CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_TYPE           (8U)     /*!< @brief schedule sort by service-type */
#define CMDC_API_SCHEDULE_SORT_TYPE_LOGICAL_CHANNEL_NUMBER (16U)    /*!< @brief schedule sort by LCN */

/**  @brief CMDC schedule-list sort parameters fields
*/
typedef struct
{
    uint32_t sortType;             /*!< @brief type of sort need in schedule-list response */
    uint32_t alpha;                /*!< @brief sort direction (+/-) for sort type alpha */
    uint32_t name;                 /*!< @brief sort direction (+/-) for sort type name */
    uint32_t type;                 /*!< @brief sort direction (+/-) for sort type type */
    uint32_t logicalChannelNum;    /*!< @brief sort direction (+/-) for sort type LCN */
    uint32_t serviceOrder;         /*!< @brief service order value*/
}CMDC_API_Schedule_Sort_Parameters_t;

/**  @brief available schedule-list direction parameters
*/
#define CMDC_API_SCHEDULE_REQUEST_DIRECTION_DEFAULT  (0U)           /*!< @brief Indicates schedule list direction default */
#define CMDC_API_SCHEDULE_REQUEST_DIRECTION_FORWARD  (0U)           /*!< @brief Indicates schedule list direction forward */
#define CMDC_API_SCHEDULE_REQUEST_DIRECTION_BACKWARD (1U)           /*!< @brief Indicates schedule list direction backward */

/**  @brief CMDC Schedule-list(grid/event list) API request fields
 *   @Note: It is the responsbility of client/application to destroy the SYSTEM-STRING
 *   handles passed in the CMDC Schedule-list request API.
*/
typedef struct
{
    SYSTEMLANG_ISO639                     lang;              /*!< @brief ISO639, 3letter language code */
    uint32_t                              windowStart;       /*!< @brief grid-window start time (in seconds) */
    uint32_t                              windowEnd;         /*!< @brief grid-window end time (in seconds) */
    uint32_t                              direction;         /*!< @brief direction in which the services are walked and returned */
    uint16_t                              skipIndex;         /*!< @brief Number of services to skip from the located service */
    uint16_t                              count;             /*!< @brief Number of services to return */
    uint16_t                              eventCount;        /*!< @brief Number of events to return for a service within the specified window */
    uint32_t                              numOfServices;     /*!< @brief Number of Service ID's in below list */
    SYSTEMSTRING_Handle                   *serviceIdList;    /*!< @brief List of CMDC Service Id's */
    SYSTEMSTRING_Handle                   resultLocator;     /*!< @brief Marker from which the results will be returned */
    CMDC_API_Schedule_Filter_Parameters_t scheduleFilterParameters;    /*!< @brief schedule-list filter parameters */
    CMDC_API_Schedule_Sort_Parameters_t   scheduleSortParameters;      /*!< @brief schedule-list sort parameters */
    CMDC_API_Schedule_Search_Parameters_t scheduleSearchParameters;    /*!< @brief schedule0list search parameters */
}CMDC_API_Schedule_Request_t;

#define CMDC_API_COUNTRY_REGION_CODE_MIN     (0U)           /*!< @brief minimum value for Country region code*/
#define CMDC_API_COUNTRY_REGION_CODE_MAX     (63U)          /*!< @brief minumum value Country region code */
#define CMDC_API_COUNTRY_REGION_CODE_INVALID (255U)         /*!< @brief invalid value Country region code */

/**  @brief CMDC country-code
*/
typedef struct
{
    uint8_t country[3];    /*!< @brief ISO3166, 3-letter country code */
}CMDC_COUNTRY_CODE;

/**  @brief CMDC Time-Offset API request fields
*/
typedef struct
{
    CMDC_COUNTRY_CODE countryCode;    /*!< @brief ISO3166, 3-letter country code */
    uint8_t           region;         /*!< @brief region in country for which offset is required */
}CMDC_API_Time_Request_t;


/***********************************************
******* CMDC Client API Response Fields ********
************************************************/
/**  @brief Description of the response fields
*    All the responses returned to the clients in the callback wiil be destroyed immediately
*    after the callback returns.
*    It is the responsibility of the client to copy the data which is needed.
*
*    If CMDC Server does not return an optional property(SYSTEMSTRING_Handle),then CMDC client shall do the following things
*    Type                               Value
*    Integer                            See corresponding fields in the structure
*    boolean                            CMDC_API_BOOLEAN_FALSE
*    SYSTEMSTRING_Handle                SYSTEMSTRING_NULL_HANDLE
*    Array                              num_of_* field should be set to 0
*    Enum                               *_UNDEF
*/


/** @brief Classification response fields for detailed classification and search classification
*/
typedef struct
{
    uint32_t                        num_of_classifications;     /*!< @brief Number of classifications */
    CMDC_API_Classification_t       *classifications;           /*!< @brief Pointer to classifications */
}CMDC_API_Classification_Response_t;

/**  @brief Classification hierarchy response fields
 *   It contains list of expanded classifications, effectively
 *   a directory structure can be constructed out of it.
*/
typedef struct
{
    uint32_t                            number_of_hierarchy_classification;     /*!< @brief Number of valid classifications. */
    CMDC_API_Expanded_Classification_t  *hierarchy_classification;              /*!< @brief Array of classification hierarchy. Valid only if number_of_hierarchy_classification > 0 and classification.And classification is not leaf*/
}CMDC_API_Classification_Hierarchy_Response_t;

/**  @brief Different contents
*/
typedef union
{
    CMDC_API_Basic_Content_t        basicContent;           /*!< @brief Instance of Basic content */
    CMDC_API_Content_t              content;                /*!< @brief Instance of Content */
    CMDC_API_Detailed_Content_t     detailedContent;        /*!< @brief Instance of Detailed content */
}CMDC_API_Response_Contents_t;

/**  @brief Content Detail/Group/Product content List Response fields
 *   Basic Content or Standard content or Detailed content
*/
typedef struct
{
    CMDC_API_Content_Size_t             contentSize;          /*!< @brief This determines which member of union CMDC_API_Response_Contents_t to be accessed*/
    uint32_t                            num_of_contents;      /*!< @brief Number of content */
    CMDC_API_Response_Contents_t        *contents;            /*!< @brief Pointer to contents */
}CMDC_API_Content_Response_t;

/**  @brief Content instance id and delivery URl list pair
*/
typedef struct
{
    SYSTEMLOCATOR_Handle    contentInstanceId;      /*!< @brief Content Instance Id */
    uint32_t                num_of_urls;            /*!< @brief Number of content */
    SYSTEMSTRING_Handle     *deliveryURLList;       /*!< @brief Pointer to contents */
}CMDC_API_Content_InstanceId_DeliveryURL_Pair_t;

/**  @brief Content delivery response
*/
typedef struct
{
    uint32_t                                            num_of_pairs;                         /*!< @brief Number of Content InstnaceId & DeliveryURL pairs */
    CMDC_API_Content_InstanceId_DeliveryURL_Pair_t      *contentInstanceIdDeliveryURLList;    /*!< @brief Content InstnaceId & DeliveryURL pairs */
}CMDC_API_Content_Delivery_URL_Response_t;

/** @brief Value and Number of contents pair
*/
typedef struct
{
    SYSTEMSTRING_Handle           keyword;               /*!< @brief Keyword value. */
    uint32_t                      number_of_contents;    /*!< @brief The number of contents the facet can be found in */
}CMDC_API_Contents_Per_Keyword_t;

/** @brief Facet value and Number of contents pair
*/
typedef struct
{
    union
    {
        CMDC_API_Content_Source_Type_t                      source;                 /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_SOURCE */
        SYSTEMLOCATOR_Handle                                channel;                /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_CHANNEL */
        SYSTEMSTRING_Handle                                 broadcaster;            /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_BROADCASTER */
        SYSTEMSTRING_Handle                                 genre;                  /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_GENRE */
        CMDC_API_Price_Filter_t                             price;                  /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_PRICE */
        CMDC_API_Content_Video_Format_Type_t                videoFormat;            /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_VIDEO_FORMAT */
        CMDC_API_Content_Filter_BroadcastDateTime_Type_t    broadcastDatetime;      /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_BROADCAST_DATETIME */
        SYSTEMLANG_ISO639                                   audioLang;              /*!< @brief value for facet type  #CMDC_API_CONTENT_FACET_AUDIO_LANGUAGE */
    }facetKey;                                                                      /*!< @brief Based on facetType one of the above field will be filled */
    uint32_t                      number_of_contents;                               /*!< @brief number of contents the facet can be found in */
}CMDC_API_Contents_Per_Facet_Value_t;

/** @brief Facet value pair
*/
typedef struct
{
    uint32_t                                facetType;                         /*!< @brief The facetType is the type of facet, possibly values #CMDC_API_CONTENT_FACET_SOURCE, #CMDC_API_CONTENT_FACET_CHANNEL, #CMDC_API_CONTENT_FACET_BROADCASTER, #CMDC_API_CONTENT_FACET_GENRE, #CMDC_API_CONTENT_FACET_PRICE, #CMDC_API_CONTENT_FACET_VIDEO_FORMAT, #CMDC_API_CONTENT_FACET_BROADCAST_DATETIME, #CMDC_API_CONTENT_FACET_AUDIO_LANGUAGE */
    uint32_t                                number_of_facet_values;            /*!< @brief The number facet values */
    CMDC_API_Contents_Per_Facet_Value_t     *facetValueAndContentCountArray;   /*!< @brief FacetValue and number of contents pair */
}CMDC_API_FacetValues_Per_FacetType_t;

/**  @brief Content List/Content Search Response fields
*/
typedef struct
{
    CMDC_API_Content_Response_t             contentResponse;        /*!< @brief Content response */
    uint32_t                                number_of_facet_types;  /*!< @brief The number facet types */
    CMDC_API_FacetValues_Per_FacetType_t    *facetsArray;           /*!< @brief Facets array*/
}CMDC_API_Content_List_Response_t;


/**  @brief Content suggestion Response fields
*/
typedef struct
{
    uint32_t                            num_of_letters;     /*!< @brief Number of letters A-Z */
    SYSTEMSTRING_Handle                 *letters;           /*!< @brief Array of letters. */
    uint32_t                            num_of_keywords;    /*!< @brief Number of keywords */
    CMDC_API_Contents_Per_Keyword_t     *keywords;          /*!< @brief Array of keywords */
}CMDC_API_Content_Suggestion_Response_t;

/**  @brief Content bookmark Response fields
*/
typedef struct
{
    uint32_t    bookmark;     /*!< @brief this represents a bookmark of a content. this is acatually elapsed time from the start time of the content*/
}CMDC_API_Content_BookMark_Response_t;

/**  @brief Popular Search Response fields
*/
typedef struct
{
    SYSTEMSTRING_Handle     name;               /*!< @brief Name of the search to be displayed. */
    SYSTEMSTRING_Handle     query;              /*!< @brief This will be the URI part of the query starting from the "/cmdc". */
}CMDC_API_Search_Response_t;


/**  @brief Popular Search Response fields
*/
typedef struct
{
    uint32_t                    num_of_searches;        /*!< @brief Number of searches */
    CMDC_API_Search_Response_t  *searches;              /*!< @brief Array of popular searches */
}CMDC_API_Popular_Searches_Response_t;

/**  @brief Recommended key type
*/
typedef enum
{
    CMDC_API_RECOMMEND_KEY_TYPE_UNDEF,                  /*!< @brief Undefined value */
    CMDC_API_RECOMMEND_KEY_TYPE_CLASSIFICATION_ID,      /*!< @brief Indicates recommendations will be based on Classification ID*/
    CMDC_API_RECOMMEND_KEY_TYPE_CHANNEL,                /*!< @brief Indicates recommendations will be based on Channel*/
    CMDC_API_RECOMMEND_KEY_TYPE_CONTENT_ID,             /*!< @brief Indicates recommendations will be based on Content ID*/
    CMDC_API_RECOMMEND_KEY_TYPE_LAST                    /*!< @brief Last value */
}CMDC_API_Recommend_Key_Type_t;

/**  @brief Recommend content fields
*/
typedef struct
{
    CMDC_API_Recommend_Key_Type_t   recommendKeyType;       /*!< @brief recommend key type*/
    union
    {
        SYSTEMLOCATOR_Handle        classificationId;       /*!< @brief Classification id to filter on demand contents. */
        SYSTEMLOCATOR_Handle        channel;                /*!< @brief The Channel is represented as a dvb triplet: dvb://onid.tsid.sid. */
        SYSTEMLOCATOR_Handle        contentId;              /*!< @brief The content id is the TVA crid. */
    }recommendedKey;                                        /*!< @brief Key based on which contents are recomended*/
    uint32_t                            num_of_contents;    /*!< @brief Number of contents */
    CMDC_API_Content_Size_t             contentSize;        /*!< @brief Size of contents */
    CMDC_API_Response_Contents_t        *contents;          /*!< @brief Array of contents */
}CMDC_API_Recommend_Content_t;

/**  @brief Keyed Recommend content fields
*/
typedef struct
{
    uint32_t                            num_of_recommended_contents;    /*!< @brief Number of contents */
    CMDC_API_Recommend_Content_t        *recommendedContents;           /*!< @brief Pointer to contents */
}CMDC_API_Keyed_Recommend_Content_Response_t;

/**  @brief Recomended response type
*/
typedef enum
{
    CMDC_API_RECOMMEND_RESPONSE_TYPE_STANDARD,      /*!< @brief Indicates Standard recommendation response */
    CMDC_API_RECOMMEND_RESPONSE_TYPE_KEYED          /*!< @brief Indicates Keyed recommendation response */
}CMDC_API_Recommend_Response_Type_t;

/**  @brief Recommend content response fields
*/
typedef struct
{
    CMDC_API_Recommend_Response_Type_t responseType;                     /*!< @brief decides which response is valid in below union */
    union
    {
        CMDC_API_Content_Response_t                 standardResponse;    /*!< @brief Standard recommended content response Instance*/
        CMDC_API_Keyed_Recommend_Content_Response_t keyedResponse;       /*!< @brief Keyed recommended content response Instance*/
    }responseTag;                                                        /*!< @brief single instance union to access the content response */
}CMDC_API_Recommend_Content_Response_t;

/**  @brief Bundle fields
*/
typedef struct
{
    SYSTEMLOCATOR_Handle    bundleId;         /*!< @brief Bundle product id. */
    xint64_t                price;            /*!< @brief Bundle price. Integer >= 0.The price is specified in 10000th of the currency, e.g. 37500 is equivalent to a price of 3.75.*/
    SYSTEMSTRING_Handle     description;      /*!< @brief Bundle description. */
    SYSTEMSTRING_Handle     proposalName;     /*!< @brief The proposal name for the bundle. */
    SYSTEMSTRING_Handle     currencySymbol;   /*!< @brief Currency symbol for price. */
}CMDC_API_Bundle_t;

/**  @brief Bundle Response fields
*/
typedef struct
{
    uint16_t                num_of_bundles;     /*!< @brief Number of eligible bundles */
    CMDC_API_Bundle_t       *bundleProposals;   /*!< @brief Array of bundle Proposals */
}CMDC_API_Bundle_Response_t;

/**  @brief Banner Message fields
*/
typedef struct
{
    CMDC_API_Message_Id_t   bannerMessageId;    /*!< @brief Message ID composed of offer id,communication id. */
    SYSTEMSTRING_Handle     bannerUri;          /*!< @brief Banner URI. Allows retrieving the banner. */
    SYSTEMSTRING_Handle     bannerLink;         /*!< @brief Message link. */
    SYSTEMSTRING_Handle     bannerLinkType;     /*!< @brief Banner Link Type. */
    SYSTEMSTRING_Handle     offer;              /*!< @brief The offer name which triggered the banner. */
}CMDC_API_Banner_Message_t;

/**  @brief Textual Message fields
*/
typedef struct
{
    CMDC_API_Message_Id_t   textMessageId;         /*!< @brief Message ID composed of offer id,communication id. */
    SYSTEMSTRING_Handle     promoText;             /*!< @brief Promotion text. */
    SYSTEMSTRING_Handle     offer;                 /*!< @brief The offer name which triggered the message. */
}CMDC_API_Text_Message_t;

/**  @brief Message type
*/
typedef enum
{
    CMDC_API_MESSAGE_TYPE_BANNER,   /*!< @brief Indicates message type is Banner */
    CMDC_API_MESSAGE_TYPE_TEXT      /*!< @brief Indicates message type is Text */
}CMDC_API_Message_Type_t;

/**  @brief Promotion Message fields
*/
typedef struct
{
    CMDC_API_Message_Type_t        messageType;       /*!< @brief Type of the message */
    union
    {
        CMDC_API_Banner_Message_t  bannerMessage;     /*!< @brief Banner Message */
        CMDC_API_Text_Message_t    textMessage;       /*!< @brief Text Message */
    }message_tag;                                     /*!< @brief Unique instance of this union, which gives access to above members */
}CMDC_API_Message_t;


/**  @brief ClassificationId and Messages pair
*/
typedef struct
{
    SYSTEMLOCATOR_Handle    classificationId;    /*!< @brief Key for the messages */
    uint32_t                num_of_messages;     /*!< @brief Number of Messages */
    CMDC_API_Message_t      *messages;           /*!< @brief Array of messages */
}CMDC_API_ClassificationId_Messages_Pair_t;

/**  @brief Get Message Response fields
*/
typedef struct
{
    uint32_t                                       num_of_keyed_messages;     /*!< @brief Number of Messages */
    CMDC_API_ClassificationId_Messages_Pair_t      *keyedMessages;            /*!< @brief Array of ClassificationId and Messages pairs */
}CMDC_API_Get_Message_Response_t;

/**  @brief Promotion Message Response fields
*/
typedef struct
{
    uint32_t                num_of_messages;     /*!< @brief Number of Messages */
    CMDC_API_Message_t      *messages;           /*!< @brief Array of Promotion messages */
}CMDC_API_Promotion_Message_Response_t;

/**  @brief Product detail response
*/
typedef struct
{
    uint32_t                         num_of_products;       /*!< @brief Number of product responses  */
    CMDC_API_Detailed_Product_t      *products;             /*!< @brief Array of products */
}CMDC_API_Product_Detail_Response_t;

/**  @brief Product list key type
*/
typedef enum
{
    CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID_AND_INSTANCE_ID,    /*!< @brief Indicates Product list key contains Content id and instance id*/
    CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID,                    /*!< @brief Indicates Product list key type is Content instance */
    CMDC_API_PRODUCT_LIST_KEY_TYPE_CHANNEL                        /*!< @brief Indicates Product list key type is Channel */
}CMDC_API_Product_List_Key_Type_t;

/**  @brief Key value pair of contentInstance/Channel and Product list
*/
typedef struct
{
    CMDC_API_Product_List_Key_Type_t    productListKeyType;     /*!< @brief indiactes the product list is keyed on channel or content instance*/
    union
    {
        SYSTEMLOCATOR_Handle    contentIdAndInstanceId;         /*!< @brief It Contains content id(TVA crid) and Content instance id(TVA imi)pair if type is CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID_AND_INSTANCE_ID, contains only content id if the type CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID*/
        SYSTEMLOCATOR_Handle    channel;                        /*!< @brief Channel for prodcuts are associated. */
    }productListKey;                                            /*!< @brief This is the unique instnace of the this union, which can give access to above members */
    uint32_t                        num_of_products;            /*!< @brief Number of products */
    CMDC_API_Detailed_Product_t     *products;                  /*!< @brief Array of detialed product. In case of default product one product with one proposal will be present */
}CMDC_API_Product_Response_t;

/** @brief Product List Response fields
*/
typedef struct
{
    uint32_t                         num_of_product_respones;     /*!< @brief Number of product responses  */
    CMDC_API_Product_Response_t      *productResponses;           /*!< @brief Array of products */
}CMDC_API_Product_List_Response_t;

/** @brief Purchased Product List Response fields
*/
typedef struct
{
    uint32_t                num_of_products;     /*!< @brief Number of products  */
    CMDC_API_Product_t      *products;           /*!< @brief Array of products */
}CMDC_API_Purchased_Product_List_Response_t;

/**  @brief ABR Services delivery info
*/
typedef struct
{
    SYSTEMSTRING_Handle                           uri;              /*!< @brief Contains the uri for the pointer file */
    CMDC_API_Service_AbrNdsDelivery_RestartType_t restartType;      /*!< @brief Present if restart supported */
    uint32_t                                      restartWindow;    /*!< @brief Present if window based restart is supported */
}CMDC_API_AbrNdsDelivery_t;

/**  @brief ABR Services delivery list
*/
typedef struct
{
    uint32_t                  numAbrNdsDelivery;    /*!< @brief Number of deliveries */
    CMDC_API_AbrNdsDelivery_t *delivery;            /*!< @brief List for delivery */
}CMDC_API_AbrNdsDelivery_List_t;

/**  @brief Genres info
*/
typedef struct
{
    uint8_t             id;      /*!< @brief Genre ID (0-255) */
    SYSTEMSTRING_Handle type;    /*!< @brief Genre name */
}CMDC_API_ServiceGenre_t;

/**  @brief Genres associated with service
*/
typedef struct
{
    uint32_t                numServiceGenre;    /*!< @brief Number of genres */
    CMDC_API_ServiceGenre_t *serviceGenres;     /*!< @brief Genre info struct */
}CMDC_API_ServiceGenre_List_t;

/**  @brief Service info structure
*/
typedef struct cmdc_api_service_t
{
    SYSTEMSTRING_Handle               id;                      /*!< @brief CMDC service-id */
    SYSTEMSTRING_Handle               name;                    /*!< @brief Service name */
    SYSTEMSTRING_Handle               description;             /*!< @brief Service description */
    SYSTEMSTRING_Handle               serviceProvider;         /*!< @brief Service provider */
    uint32_t                          logicalChannelNumber;    /*!< @brief EPG channel number */
    SYSTEMLOCATOR_Handle              dvbTriplet;              /*!< @brief DVB triplet for this service */
    SYSTEMSTRING_Handle               uri;                     /*!< @brief uri for the content */
    CMDC_API_Boolean_Type_t           runningStatus;           /*!< @brief If true, this service is broadcasting */
    CMDC_API_Boolean_Type_t           drmProtected;            /*!< @brief if true, this service is drm-protected */
    CMDC_API_Boolean_Type_t           scheduleAvailale;        /*!< @brief If true, schedule may be available for this service */
    CMDC_API_Boolean_Type_t           nowNextAvailale;         /*!< @brief If true, details of current and next-event may be available */
    CMDC_API_Boolean_Type_t           hidden;                  /*!< @brief If true, service is not listed in EPG */
    CMDC_API_Service_Record_Control_t recordControl;           /*!< @brief Controls how events on the channel are recorded */
    CMDC_API_Service_Replay_Control_t replayControl;           /*!< @brief Controls how playback of a recorded event on the service should be handled */
    SYSTEMSTRING_Handle               serviceType;             /*!< @brief Type of service */
    CMDC_API_Media_List_t             mediaList;               /*!< @brief Service presentation media */
    CMDC_API_ServiceGenre_List_t      genresList;              /*!< @brief List of Genres Associated with service */
    CMDC_API_AbrNdsDelivery_List_t    abrNdsDeliveryList;      /*!< @brief Included for services delivered using ABR mechanism */
    SYSTEMSTRING_Handle               locator;                 /*!< @brief Locator for the list of data returned in response */
}CMDC_API_Service_t;

/**  @brief serviceList response fields
*/
typedef struct
{
    uint32_t           numServices;    /*!< @brief Number of services returned in response */
    CMDC_API_Service_t *services;      /*!< @brief Individual service information structure */
}CMDC_API_Service_List_Response_t;

/**  @brief Event schedule response fields
*/
typedef struct
{
    CMDC_API_Service_t service;                      /*!< @brief Service for which this event schedule belongs */
    uint32_t numOfContent;                           /*!< @brief Number of events returned */
    CMDC_API_Detailed_Content_t *detailedContent;    /*!< @brief Detailed content containing event info */
    SYSTEMSTRING_Handle gridLocator;                 /*!< @brief Locator for list of data returned by request */
}CMDC_API_Service_Schedule_t;

/**  @brief gridList/Schedule response fields
*/
typedef struct
{
    uint32_t                    numOfServiceSchedule;    /*!< @brief Number of services for which schedule is available */
    CMDC_API_Service_Schedule_t *serviceSchedule;        /*!< @brief Event schedule response structure */
}CMDC_API_Schedule_Response_t;


/**  @brief Time Offset info fields
*/
typedef struct
{
    CMDC_COUNTRY_CODE countryCode;        /*!< @brief The country the offset applies to, ISO3166 3-letter country-code */
    uint8_t           region;             /*!< @brief Region within the country the offset applies to, Integer(0-63) */
    int32_t           localTimeOffset;    /*!< @brief local time-offset. Positive or negative offset in seconds */
    xuint64_t         timeOfChange;       /*!< @brief Time and date, offset is to be applied as number of milliseconds since Epoch(UTC) */
}CMDC_API_Time_Offset_Info;

/**  @brief timeOffset response fields
*/
typedef struct
{
    xuint64_t                 utcTime;         /*!< @brief Current time as number of milliseconds since Epoch(UTC) */
    uint8_t                   numOfOffsets;    /*!< @brief Number of time offsets available */
    CMDC_API_Time_Offset_Info *offsetInfo;     /*!< @brief Array of time offsets indexed by country and region */
}CMDC_API_Time_Detail_Response_t;


/**  @brief CMDC Client Response structure
            error_response member alone will be valid in case of SYSTEM_STATUS is CMDC_API_STATUS_FAILED
            In case of SYTEM_STATUS is CMDC_API_STATUS_OK error_response will be invalid
            In case of SYTEM_STATUS is CMDC_API_STATUS_PARTIAL Both error response and the actual response are valid
*/
typedef struct
{
    uint32_t                                            total;                              /*!< @brief Total number fulfilling the requests */
    CMDC_API_Retrieval_Type_t                           responseType;                       /*!< @brief Type of response */
    CMDC_API_Error_Response_t                           error_response;                     /*!< @brief This is valid only when SYSTEM_STATUS returned in the response callback is CMDC_API_STATUS_FAILED or CMDC_API_STATUS_PARTIAL */
    union
    {
        CMDC_API_Classification_Response_t              classification_response;            /*!< @brief Classification Detail & Search */
        CMDC_API_Classification_Hierarchy_Response_t    classification_hierarchy_response;  /*!< @brief Classification hierarchy */
        CMDC_API_Content_Response_t                     content_response;                   /*!< @brief Content Detail, Group member, Product content list response*/
        CMDC_API_Content_Delivery_URL_Response_t        content_delivery_response;          /*!< @brief Content Delivery response */
        CMDC_API_Content_List_Response_t                content_list_response;              /*!< @brief Content list & Search response */
        CMDC_API_Content_Suggestion_Response_t          content_suggestion_response;        /*!< @brief Content suggestion response */
        CMDC_API_Content_BookMark_Response_t            content_bookmark_response;          /*!< @brief Content bookmark response */
        CMDC_API_Popular_Searches_Response_t            popular_searches_response;          /*!< @brief Popular searches response*/
        CMDC_API_Recommend_Content_Response_t           recommend_content_response;         /*!< @brief Preference based/Context based Recommended content response*/
        CMDC_API_Bundle_Response_t                      bundle_promotion_response;          /*!< @brief Bundle Prmotion response */
        CMDC_API_Get_Message_Response_t                 get_message_response;               /*!< @brief Get Message response */
        CMDC_API_Promotion_Message_Response_t           promotion_message_response;         /*!< @brief Promotion message response */
        CMDC_API_Product_Detail_Response_t              product_detail_response;            /*!< @brief Product detail response */
        CMDC_API_Product_List_Response_t                product_list_response;              /*!< @brief Content and channel product list response*/
        CMDC_API_Purchased_Product_List_Response_t      purchased_product_list_response;    /*!< @brief Purchased product list response*/
        uint8_t*                                        reserve_product_response;           /*!< @brief Reserve product response*/
        CMDC_API_Service_List_Response_t                service_list_response;              /*!< @brief Service-list response */
        CMDC_API_Schedule_Response_t                    schedule_response;                  /*!< @brief Grid-list (event-list) response */
        CMDC_API_Time_Detail_Response_t                 time_detail_response;               /*!< @brief Detailed time-info response */
    }response_tag;                                                                          /*!< @brief This is the unique instnace of the this union, which can give access to above members */
}CMDC_API_Response_t;

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize CMDC Client library
 *  This should be called before any call the CMDC client is made.
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Init() failed
 */

SYSTEM_STATUS CMDC_API_Init(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Terminate CMDC Client library
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Terminate() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Terminate() failed
 */

SYSTEM_STATUS CMDC_API_Terminate(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by client of CMDC to set server location
 *
 * @param[in]
 *  location Unique identifier to track the request
 * @retval  CMDC_API_STATUS_OK         CMDC_API_SetServerLocation() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_SetServerLocation() failed
 * @pre     CMDC_API_Init() must have been called before.
 *
 * @deprecated
 * This function should not be called anymore. Use CMDC_API_SetServerDetails() instead.
 */

SYSTEM_STATUS CMDC_API_SetServerLocation(SYSTEMSTRING_Handle location);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by client of CMDC to set server details
 *
 * @param[in]
 *  location CMDC server address for communication
 *  timeout  Timeout for request
 *  retries   Number of request tries
 * @retval  CMDC_API_STATUS_OK         CMDC_API_SetServerDetails() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_SetServerDetails() failed
 * @pre     CMDC_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_SetServerDetails(SYSTEMSTRING_Handle location, uint32_t timeout, uint8_t retries);
/** @endcond */



/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by client of CMDC to set localization information
 *
 * @param[in]
 * localization_info the strucutre contains the params to form regionId
 *
 * @retval  CMDC_API_STATUS_OK         CMDC_API_SetLocalizationInformation() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_SetLocalizationInformation() failed
 * @pre     CMDC_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_SetLocalizationInformation(const CMDC_API_Localization_Info_t *localization_info);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by SPM to set STB/CPE id and household id
 *
 * @param[in]
 * stb_id is non empty string
 *
 * @param[in]
 * household_id is non empty string
 *
 * @retval  CMDC_API_STATUS_OK         CMDC_API_SetClientInfo() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_SetClientInfo() failed
 * @pre     CMDC_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Sets the min and max delay period for the requests
 *
 * @param[in]
 * randomize_min_val randomized minimum value
 *
 * @param[in]
 * randomize_max_val randomized maximum value
 *
 * @retval  CMDC_API_STATUS_OK         CMDC_API_ConfigureRandomizeTimeRange() is successful
 * @retval  CMDC_API_STATUS_FAILED     CMDC_API_ConfigureRandomizeTimeRange() failed
 * @pre     CMDC_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_API_ConfigureRandomizeTimeRange(uint32_t randomize_min_val, uint32_t randomize_max_val);
/** @endcond */

/** @brief Client config type values
*/
typedef enum
{
    CMDC_API_CLIENT_CONFIG_TYPE_UNDEF = -1,                             /*!< @brief Undefined value */
    CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT,     /*!< @brief To indicate whether registered handle will be used by multiple context or single context */
    CMDC_API_CLIENT_CONFIG_TYPE_LAST                                    /*!< @brief The last value */
}CMDC_API_Client_Config_Type_t;

/** @brief Client config data fields
*          This structure is supposed to be used by the clients to set the configuration data
*          needed by CMDC client. the data can be of any type as ecaplined in corresponding
*          enum values.
*/
typedef struct
{
    CMDC_API_Client_Config_Type_t   configType;     /*!< @brief The config type */
    void                            *data;          /*!< @brief The data asociated with the config type. As of now no need to set any data for sole config type #CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT, But in future type of the data will be expalined the corrsponding enum values */
}CMDC_API_Client_Config_Data_t;

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is Registeration of Client with  CMDC client library. Before making any CMDC request client must register.
 *  And the registered handle should be passed to all the CMDC request. So it is easy to maintain Data Structure per client
 *  basis.
 *
 * @param[in]
 * component_name Name of the component
 *
 * @param[out]
 * clientHandle The registered Client handle will be returned from CMDC as output parameter
 *
 * @param[in]
 * number_of_config_data Number of config data set by the client
 *
 * @param[in]
 * configDataArr The array of config data
 *
 *
 * @retval CMDC_API_STATUS_OK     if CMDC_RegisterClientComponent() is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_RegisterClientComponent() is Failed  */


SYSTEM_STATUS CMDC_RegisterClientComponent(uint8_t                       *component_name,
                                           CMDC_ClientRegister_Handle    *clientHandle,
                                           uint32_t                      number_of_config_data,
                                           CMDC_API_Client_Config_Data_t *configDataArr);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is DeRegisteration of Client with  CMDC client library . .
 *
 * @param[in]
 *  clientHandle The registered Client handle will be passed as Input Parameter.
 *  @retval CMDC_API_STATUS_OK     if CMDC_UnRegisterClientComponent is successful.
 *  @retval CMDC_API_STATUS_FAILED if CMDC_UnRegisterClientComponent is Failed

 */

SYSTEM_STATUS CMDC_UnRegisterClientComponent(CMDC_ClientRegister_Handle clientHandle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which CMDC client library exposes to the client to facilitate the retrieval of CMDC response
 *  from the CMDC server asynchronously
 *
 * @param[in]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @param[in]
 *  status Response retrieval status
 *
 *  CMDC_API_STATUS_OK                     If response reteieval is successful
 *  CMDC_API_STATUS_PARTIAL                If retrieval is partial, CMDC server returns a top level error with partial response
 *  CMDC_API_STATUS_TIMEOUT                If HTTP response times out
 *  CMDC_API_STATUS_FAILED                 If response retrieval fails
 *  CMDC_API_STATUS_INVALID_PARAMETER      If response retrieval fails due to bad requests
 * @param[out]
 *  response A pointer to the response structure
 *  CMDC Client library shall allocate & construct the structure as per the response.
 *  CMDC's client should copy the structure in its own memory based upon the response type.
 *  After the callback returns CMDC client library shall deallocate the resources
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent  must have been called before.
 */
typedef void(*CMDC_API_RetrievalListenerCb)(CMDC_API_Request_Handle request_handle,
                                            CMDC_API_UserTag        user_tag,
                                            SYSTEM_STATUS           status,
                                            CMDC_API_Response_t     *response);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes 2 different functionalities
 *  Classification API
 *       a. Classification detail
 *       b. Classification hierarchy
 *       c. Classification search on channel
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  client_registered_handle The registered Client handle returned from CMDC
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Classification_Request_t containing any of the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @retval  CMDC_API_STATUS_OK      If CMDC_API_Classification_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED  If CMDC_API_Classification_Request() failed
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER     If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 */

SYSTEM_STATUS CMDC_API_Classification_Request(CMDC_API_Request_Handle           *handle,
                                              CMDC_ClientRegister_Handle        client_registered_handle,
                                              CMDC_API_RetrievalListenerCb      callback,
                                              CMDC_API_Classification_Request_t *request,
                                              CMDC_API_UserTag                  user_tag);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes 8 different functionalities
 *  Content API
 *       a. Content detail
 *       b. Content delivery
 *       c. Content group member
 *       d. Content list
 *       e. Content search
 *       f. Content suggestion
 *       g. Content bookmark
 *       h. Product content list
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  client_registered_handle The registered Client handle returned from CMDC
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Content_Request_t containing any of the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @retval  CMDC_API_STATUS_OK     If CMDC_API_Content_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED If CMDC_API_Content_Request() failed
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER     If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 */

SYSTEM_STATUS CMDC_API_Content_Request(CMDC_API_Request_Handle      *handle,
                                       CMDC_ClientRegister_Handle   client_registered_handle,
                                       CMDC_API_RetrievalListenerCb callback,
                                       CMDC_API_Content_Request_t   *request,
                                       CMDC_API_UserTag             user_tag);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes one functionality only Popular search
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  client_registered_handle The registered Client handle returned from CMDC
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Popular_Search_Request_t containing any of the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @retval  CMDC_API_STATUS_OK      If CMDC_API_Popular_Search_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED  If CMDC_API_Popular_Search_Request() failed
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER     If mandatory parameters are missing
 * @pre     CMDC_API_Init()  & CMDC_RegisterClientComponent must have been called before.
 */

SYSTEM_STATUS CMDC_API_Popular_Search_Request(CMDC_API_Request_Handle           *handle,
                                              CMDC_ClientRegister_Handle        client_registered_handle,
                                              CMDC_API_RetrievalListenerCb      callback,
                                              CMDC_API_Popular_Search_Request_t *request,
                                              CMDC_API_UserTag                  user_tag);
 /** @endcond */

 /** @cond PUBLIC_API */
 /*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes 3 different functionalities
 *  Content Recommendation
 *       a. Recommended content by preference
 *       b. Recommended content by context
 *       c. Content Rating
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  client_registered_handle The registered Client handle returned from CMDC
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Content_Recommendation_Request containing any of the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @retval  CMDC_API_STATUS_OK      If CMDC_API_Content_Recommendation_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED  If CMDC_API_Content_Recommendation_Request() failed
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER     If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 */
SYSTEM_STATUS CMDC_API_Content_Recommendation_Request(CMDC_API_Request_Handle                   *handle,
                                                      CMDC_ClientRegister_Handle                client_registered_handle,
                                                      CMDC_API_RetrievalListenerCb              callback,
                                                      CMDC_API_Content_Recommendation_Request_t *request,
                                                      CMDC_API_UserTag                          user_tag);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes 5 different functionalities
 *  Promotion API
 *       a. Redeem coupon
 *       b. Bundle proposal
 *       c. Get message
 *       d. Click message
 *       e. Promotion message
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  client_registered_handle The registered Client handle returned from CMDC
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Promotion_Request_t containing any of the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @retval  CMDC_API_STATUS_OK       If CMDC_API_Promotion_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED   If CMDC_API_Promotion_Request() failed
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER     If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 */
SYSTEM_STATUS CMDC_API_Promotion_Request(CMDC_API_Request_Handle      *handle,
                                         CMDC_ClientRegister_Handle   client_registered_handle,
                                         CMDC_API_RetrievalListenerCb callback,
                                         CMDC_API_Promotion_Request_t *request,
                                         CMDC_API_UserTag             user_tag);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes 6 different functionalities
 *  Product API
 *       a. Product detail
 *       b. Channel product list
 *       c. Content product list
 *       d. Purchase product
 *       e. Purchased product list
 *       f. Reserve product
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  client_registered_handle The registered Client handle returned from CMDC
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Product_Request_t containing any of the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @retval  CMDC_API_STATUS_OK      If CMDC_API_Product_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED  If failed
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER     If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 */

SYSTEM_STATUS CMDC_API_Product_Request(CMDC_API_Request_Handle      *handle,
                                       CMDC_ClientRegister_Handle   client_registered_handle,
                                       CMDC_API_RetrievalListenerCb callback,
                                       CMDC_API_Product_Request_t   *request,
                                       CMDC_API_UserTag             user_tag);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes only one functionality
 *  Acquisition of services and their deliveriry mechanisms based on region filter
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Service_Request_t containing the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @param[in]
 * client_registered_handle handle to the registered client
 *
 * @retval  CMDC_API_STATUS_OK    If request succeeds
 * @retval  CMDC_API_STATUS_FAILED    If fails
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER    If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 */
SYSTEM_STATUS CMDC_API_Service_Request(CMDC_API_Request_Handle     *handle,
                                       CMDC_ClientRegister_Handle   client_registered_handle,
                                       CMDC_API_RetrievalListenerCb callback,
                                       CMDC_API_Service_Request_t   *request,
                                       CMDC_API_UserTag             user_tag);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes only one functionality
 *  Schedule Info request for list of services or specific service or specific schedule instance
 *
 * @param[out]
 *  handle Unique identifier to track the request
 *
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 *
 * @param[in]
 *  request Pointer to CMDC_API_Schedule_Request_t containing the above mentioned request
 *
 * @param[in]
 *  user_tag Client user tag
 *
 * @param[in]
 *  client_registered_handle handle to the registered client
 *
 * @retval  CMDC_API_STATUS_OK    If request succeeds
 * @retval  CMDC_API_STATUS_FAILED    If fails
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER    If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent  must have been called before.
 */
SYSTEM_STATUS CMDC_API_Schedule_Request(CMDC_API_Request_Handle      *handle,
                                        CMDC_ClientRegister_Handle   client_registered_handle,
                                        CMDC_API_RetrievalListenerCb callback,
                                        CMDC_API_Schedule_Request_t  *request,
                                        CMDC_API_UserTag             user_tag);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes only one functionality
 *  Used to get detailed time information (utc-time, local timezone offset info)
 * @param[out]
 *  handle Unique identifier to track the request
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 * @param[in]
 *  request Pointer to CMDC_API_Time_Request_t containing the above mentioned request
 * @param[in]
 *  user_tag Client user tag
 * @param[in]
 * client_registered_handle
 * @retval  CMDC_API_STATUS_OK   If request succeeds
 * @retval  CMDC_API_STATUS_FAILED   If fails
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER     If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent  must have been called before.
 */
SYSTEM_STATUS CMDC_API_Time_Request(CMDC_API_Request_Handle      *handle,
                                    CMDC_ClientRegister_Handle   client_registered_handle,
                                    CMDC_API_RetrievalListenerCb callback,
                                    CMDC_API_Time_Request_t      *request,
                                    CMDC_API_UserTag             user_tag);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to cancel a request which has been registered after calling CMDC_API_Request()
 *
 * @param[in]
 *  request_handle Unique identifier to track the request
 *
 * @param[in]
 *  client_registered_handle The registered Client handle returned from CMDC
 *
 * @retval  CMDC_API_STATUS_OK       CMDC_API_CancelRequest() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_CancelRequest() failed
 * @pre     CMDC_API_Request() must have been called before.
 */
SYSTEM_STATUS CMDC_API_CancelRequest(CMDC_API_Request_Handle    request_handle,
                                     CMDC_ClientRegister_Handle client_registered_handle);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This can be  called by CMDC's client to initalize for each request structure  with default values.
 *  This will also help if few metadata is added and then the existing cleints have not to bother about initializing the data, else every clients modification.
 *  Please note this should be called in the Client's context.
 *  The structures which are passed to the apis should be passed to this function,
 *  which contains union of individual request structres.
 *  Supported structres are
 *  a. CMDC_API_Classification_Request_t
 *  b. CMDC_API_Content_Request_t
 *  c. CMDC_API_Popular_Search_Request_t
 *  d. CMDC_API_Content_Recommendation_Request_t
 *  e. CMDC_API_Promotion_Request_t
 *  f. CMDC_API_Product_Request_t
 *
 * @param[in]
 *  request_type Unique type to differentiate each request
 *
 * @param[in,out]
 *  object valid object of the request as clients knows the type of the request structure, expecting client to send the valid structure,
 *  Which will be filled back with default values depending on the retreival type.
 *
 * @retval  CMDC_API_STATUS_OK       CMDC_API_Constructor_Request_Object() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Constructor_Request_Object() failed
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 */
SYSTEM_STATUS CMDC_API_Constructor_Request_Object(CMDC_API_Retrieval_Type_t request_type,
                                                  void *object);

/** @endcond */




/*
@code
Usage Example:
Explained about the Request and Response API usage -
This is a very approximate exampleof how we can use this CMDC API.

App_main()
{
    CMDC_API_Request_Handle     handle;
    CMDC_API_Classification_Request_t   request;
    int num_of_classif = 1;
    // A locator
    SYSTEMLOCATOR_Handle locator;

    // Set the request type
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL;

    // As requestType is CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,detail field of request_tag is chosen
    // Assuming only one classification id in this example
    // Classification ID is a TVA group CRID
    // CRID & IMI parameters are expected to be SYSTEMLOCATOR_Handle

    request.request_tag.detail.num_of_classifications = num_of_classif;

    // Allocate memory for request.request_tag.detail.classificationId
    // Proper PROTOCOL & TYPE need to be defined in the SYSTEMLOCATOR
    // Some property need to bes set.this is not yet defined i guess
    // Only for illustration purpose,malloc is used

    request.request_tag.detail.classificationId = (SYSTEMLOCATOR_Handle*)malloc(num_of_classif*sizeof(SYSTEMLOCATOR_Handle));

    status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_XXX,
                                       SYSTEMLOCATOR_TYPE_YYY,
                                       &locator);
    status = SYSTEMLOCATOR_SetIntegerProperty(locator,
                                              SYSTEMLOCATOR_PROPID_I_AAAA_ID,
                                              (uint32_t)a_id);
    status = SYSTEMLOCATOR_SetIntegerProperty(locator,
                                              SYSTEMLOCATOR_PROPID_I_BBBB_ID,
                                              (uint32_t)b_id);
    status = SYSTEMLOCATOR_SetIntegerProperty(locator,
                                              SYSTEMLOCATOR_PROPID_I_CCCC_ID,
                                              (uint32_t)c_id);

    request.request_tag.detail.classificationId[0] = locator;

    // This is to flag lang field is not set
    // request.request_tag.detail.lang = SYSTEMLANG_NONE;
    // user_tag is set as 0 for simplicity
    if(CMDC_API_STATUS_OK == CMDC_API_Classification_Request(&handle,Client_ResponseListenerCb,&request,0))
    {
        // Succedded
    }
    else
    {
        // Failed - do the needful
    }
}

// Call back Implementation

void Client_ResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                    CMDC_API_UserTag          user_tag,
                                    SYSTEM_STATUS             status,
                                    CMDC_API_Response_t       *response)
{
    // This call should not be blocking
    if(status == CMDC_API_STATUS_OK)
    {
        // No need to check user_tag if not set
        // response->total field is given for paging,may be useful for Content API's
        switch(response->responseType)
        {
        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL:
            // here we are expecting one classification detail response
            if(response->response_tag.classification_response.num_of_classifications != 0)
            {
                // At this point we can copy
                // response->response_tag.classification_response.classifications  to the client's internal structure
                //can do the rest of the processing
            }
            break;

        // other cases are not shown
        default:
            break;
        }
    }
    else
    {
        // Process errors
    }
}
@endcode
*/

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_API_H */
