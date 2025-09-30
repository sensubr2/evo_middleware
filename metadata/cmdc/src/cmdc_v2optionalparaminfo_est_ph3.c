/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include "cmdc_api_common.h"
#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_stringtoval.h"
#include "cmdc_v2optionalparaminfo.h"
#include "cmdc_property.h"


static CMDC_Request_Param_Config_t optionaParamInfo[] =
{
    {
        (uint32_t)CMDC_API_FILTER_S_CATALOGUE_ID,
        (uint8_t *)"&catalogueId=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
        (uint8_t *)"/ContentId",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CA_SYSTEM_ID,
        (uint8_t *)"&caSystemId=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_PROFILE_ID,
        (uint8_t *)"&clientId=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CLIENT_ID,
        (uint8_t *)"&clientId=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLNG_LANGUAGE,
        (uint8_t *)"&lang=",
        CMDC_FILTER_PARAM_TYPE_SYSLANG,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CURRENCY,
        (uint8_t *)"&currency=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_LOCATOR,
        (uint8_t *)"&locator=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SKIP_INDEX,
        (uint8_t *)"&skipIndex=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_COUNT,
        (uint8_t *)"&count=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_IS_PURCHASABLE,
        (uint8_t *)"&isPurchasable",
        CMDC_FILTER_PARAM_TYPE_NO_VALUE, /*! <@brief - Only keyword string(flag) '&isPurchasable' is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set filter is ignored */
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_IS_PLAYABLE,
        (uint8_t *)"&isPlayable",
        CMDC_FILTER_PARAM_TYPE_NO_VALUE, /*! <@brief - Only keyword string(flag) '&isPurchasable' is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set filter is ignored */
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_OFFER_ID,
        (uint8_t *)"&offerId=",
        CMDC_FILTER_PARAM_TYPE_UINT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_MARKETING_TARGET,
        (uint8_t *)"&marketingTarget=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_FILTER_IS_ENTITLED,
        (uint8_t *)"&filter=entitled~",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_LOCALE,
        (uint8_t *)"&locale=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_VERSION,
        (uint8_t *)"&version=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_REGION_ID,
        (uint8_t *)"&region=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    }
};



/*Sort direction is set to + by default*/
static CMDC_Request_Param_Config_t sortParamInfo[] = {
{(uint32_t)CMDC_API_PB_SORT_TYPE_UNDEF,                  (uint8_t *)"", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_PRIORITY,               (uint8_t *)"priority", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_EXPIRY_DATE_TIME,       (uint8_t *)"expiryDateTime", CMDC_FILTER_PARAM_TYPE_UNDEF},
};



static CMDC_Param_Enum_Value_Mapping_t filterEnumValueMapping[] =
{
    
    /* start of Response Property Strings to Enum Mappings */
     {
        0U,
        (uint32_t)CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE",
        12U,
        {
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_POSTER,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_POSTER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1" /*poster*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_TRAILER,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_TRAILER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1"/*trailer*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_BOX_COVER,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_BOX_COVER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.2" /*box cover*/
            },
            {
                CMDC_API_PB_MEDIA_TYPE_THUMBNAIL,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_THUMBNAIL",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.1"/*Thumbnail*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_BARKER_CHANNEL,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_BARKER_CHANNEL",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.3"  /*barker channel*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_HELP_VIDEO,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_HELP_VIDEO",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2"  /*Help Video*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_THEATRE,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_THEATRE",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.3"  /*Theatre Poster*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.4.1"  /*Provider Logo*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_LOGO,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_LOGO",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.1"  /*Classification Logo*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_LOGO_HIGHLIGHTED,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_LOGO_HIGHLIGHTED",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.2"  /*Classification Logo 2*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_ARR,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_ARR",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:9.1"  /*ARR*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_SVOD,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_SVOD",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:3.8.6" /*SVOD Classification*/
            },
            {CMDC_API_PB_MEDIA_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE",
        11U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB",
                (uint8_t *)"dvb"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR",
                (uint8_t *)"ndsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL",
                (uint8_t *)"pdl"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP",
                (uint8_t *)"vodrtsp"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR",
                (uint8_t *)"hlsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR",
                (uint8_t *)"smoothabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR",
                (uint8_t *)"mpegdashabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS",
                (uint8_t *)"udpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS",
                (uint8_t *)"rtpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR",
                (uint8_t *)"pvr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE",
                (uint8_t *)"file"
            },
            {CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME",
        10U,
        {
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_DVB,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_DVB",
                (uint8_t *)"dvb"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_MPAA,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_MPAA",
                (uint8_t *)"mpaa"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_USTV,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_USTV",
                (uint8_t *)"ustv"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_OFRB,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_OFRB",
                (uint8_t *)"ofrb"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CSTV,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CSTV",
                (uint8_t *)"cstv"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_FCTV,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_FCTV",
                (uint8_t *)"fctv"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_RQC,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_RQC",
                (uint8_t *)"rqc"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CUSTOM,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CUSTOM",
                (uint8_t *)"custom"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_XSI,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_XSI",
                (uint8_t *)"xsi"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CCNR,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CCNR",
                (uint8_t *)"ccnr"
            },
            {CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE,
        0U,
        (uint8_t *)"INVALID SECTION",
        4U,
        {
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD",
                (uint8_t *)"&q="
            },
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING",
                (uint8_t *)"&qs="
            },
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING",
                (uint8_t *)"&searchCriterion="
            },
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD",
                (uint8_t *)"&searchField="
            },
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_DIRECTION,
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_DIRECTION_FORWARD,
                (uint8_t *)"CMDC_API_PB_DIRECTION_FORWARD",
                (uint8_t *)"forward"
            },
            {
                (uint32_t)CMDC_API_PB_DIRECTION_BACKWARD,
                (uint8_t *)"CMDC_API_PB_DIRECTION_BACKWARD",
                (uint8_t *)"backward"
            },
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_DELIVERY_TYPE,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE",
        12U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB",
                (uint8_t *)"dvb"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR",
                (uint8_t *)"ndsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL",
                (uint8_t *)"pdl"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP",
                (uint8_t *)"vodrtsp"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR",
                (uint8_t *)"hlsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR",
                (uint8_t *)"smoothabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR",
                (uint8_t *)"mpegdashabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS",
                (uint8_t *)"udpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS",
                (uint8_t *)"rtpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR",
                (uint8_t *)"pvr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE",
                (uint8_t *)"file"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_BROWSER,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_BROWSER",
                (uint8_t *)"browser"
            }
        }
      }
    
};


static CMDC_Param_BitMap_Value_Mapping_t filterBitmapValueMapping[CMDC_URLG_MAX_BITFIELDS] = {
{(uint32_t)CMDC_API_FILTER_I_FACET_TYPE,
                                {
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_SOURCE,
                                        (uint8_t *)"source"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_CHANNEL,
                                        (uint8_t *)"channel"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_BROADCASTER,
                                        (uint8_t *)"broadcaster"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_GENRE,
                                        (uint8_t *)"genre"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_TARIFF,
                                        (uint8_t *)"tariff"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_VIDEO_FORMAT,
                                        (uint8_t *)"videoFormat"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME,
                                        (uint8_t *)"broadcastDateTime"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_AUDIO_LANGUAGE,
                                        (uint8_t *)"audioLanguage"
                                    },
                                    {
                                        CMDC_API_PB_CONTENT_FACET_PROVIDER_GROUP,
                                        (uint8_t *)"providerGroup"
                                    },
                                    {
                                        CMDC_API_PB_CONTENT_FACET_TEXT,
                                        (uint8_t *)"text"
                                    },
                                    {
                                        CMDC_API_PB_CONTENT_FACET_SERVICE_ID,
                                        (uint8_t *)"serviceId"
                                    }
                               }
},
{(uint32_t)CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,
                                        {
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_TITLE,
                                                (uint8_t *)"title"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_CAST,
                                                (uint8_t *)"cast"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_SYNOPSIS,
                                                (uint8_t *)"synopsis"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_KEYWORD,
                                                (uint8_t *)"keyword"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_SORTTITLE,
                                                (uint8_t *)"sortTitle"
                                            },
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL}
                                        }
},
{(uint32_t)CMDC_API_FILTER_I_SOURCE,
                                        {
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_VOD,
                                                (uint8_t *)"vod"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_LTV,
                                                (uint8_t *)"ltv"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_WIDGET,
                                                (uint8_t *)"widget"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_PDL,
                                                (uint8_t *)"pdl"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_XPUSH,
                                                (uint8_t *)"xpush"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SOURCE_PVR,
                                                (uint8_t *)"pvr"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SOURCE_HN,
                                                (uint8_t *)"hn"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SOURCE_GROUP,
                                                (uint8_t *)"group"
                                            },
                                            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, NULL}
                                        }
},
{(uint32_t)CMDC_API_FILTER_I_FACET_TEXT,
                                        {
                                            {
                                                (uint32_t)CMDC_API_PB_FACET_TEXT_TYPE_TITLE,
                                                (uint8_t *)"title"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_FACET_TEXT_TYPE_CAST,
                                                (uint8_t *)"cast"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_FACET_TEXT_TYPE_KEYWORD,
                                                (uint8_t *)"keyword"
                                            },
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL}
                                        }
}};

static CMDC_Param_Sysloc_Propid_Mapping_t filterSyslocPropIdMapping[CMDC_URLG_MAX_SYSLOC_PROPS]={
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_DEFAULT_PRODUCT_CLASSIFICATION_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID, SYSTEMLOCATOR_PROPID_S_IMI_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_PRODUCT_ID, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_PRODUCT_PROPOSAL_ID, SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID},
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
    {(uint32_t)CMDC_API_FILTER_SYSLOC_SERVICE_LIST, SYSTEMLOCATOR_PROPID_S_SERVICE_KEY}
#else
    {(uint32_t)CMDC_API_FILTER_SYSLOC_SERVICE_LIST, SYSTEMLOCATOR_PROPID_S_CMDC_SERVICE_ID}
#endif
    /*{CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID_LIST, SYSTEMLOCATOR_PROPID_S_IMI_URI}*/
};

/*this is array of requests which needs region Id*/
static CMDC_API_Retrieval_Type_t ReqNeedregionIdArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,
    CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
    CMDC_API_RETRIEVAL_TYPE_GRID_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY,
    /*CQ1558610- regionID needed for KV Recommendations*/
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION
};

/*this is array of requests which needs catalogue Id*/
static CMDC_API_Retrieval_Type_t ReqNeedCatalogueIdArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,
    CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST,
    /*CQ1558610- catalougeID needed for KV Recommendations*/
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION
};

/* This is array of requests which needs location Id */
static CMDC_API_Retrieval_Type_t ReqNeedLocationIdArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_MARKETING_TARGET
};

/*this is array of requests which needs locale*/
static CMDC_API_Retrieval_Type_t ReqNeedLocaleArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
    CMDC_API_RETRIEVAL_TYPE_GRID_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,
    CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_OFFER_LIST,
    CMDC_API_RETRIEVAL_TYPE_PROVIDER_GROUP_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION
};



CMDC_Request_Param_Config_t* CMDC_Urlg_Get_OptionaParamInfo(void)
{
    return optionaParamInfo;
}

uint32_t CMDC_Urlg_Get_OptionaParamInfoSize(void)
{
    return  sizeof(optionaParamInfo)/sizeof(optionaParamInfo[0]);
}


CMDC_Request_Param_Config_t* CMDC_Urlg_Get_SortParamInfo(void)
{
    return sortParamInfo;
}

uint32_t CMDC_Urlg_Get_SortParamInfoSize(void)
{
    return  sizeof(sortParamInfo)/sizeof(sortParamInfo[0]);
}

CMDC_Param_Enum_Value_Mapping_t* CMDC_Urlg_Get_FilterEnumValueMapping(void)
{
    return filterEnumValueMapping;
}

uint32_t CMDC_Urlg_Get_FilterEnumValueMappingSize(void)
{
    return  sizeof(filterEnumValueMapping)/sizeof(filterEnumValueMapping[0]);
}


CMDC_Param_BitMap_Value_Mapping_t* CMDC_Urlg_Get_FilterBitmapValueMapping(void)
{
    return filterBitmapValueMapping;
}

CMDC_Param_Sysloc_Propid_Mapping_t* CMDC_Urlg_Get_FilterSyslocPropIdMapping(void)
{
    return filterSyslocPropIdMapping;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedregionIdArray(void)
{
    return ReqNeedregionIdArray;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedCatalogueIdArray(void)
{
    return ReqNeedCatalogueIdArray;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedLocationIdArray(void)
{
    return ReqNeedLocationIdArray;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedLocaleArray(void)
{
    return ReqNeedLocaleArray;
}

uint32_t CMDC_Urlg_Get_ReqNeedregionIdArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedregionIdArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}
uint32_t CMDC_Urlg_Get_ReqNeedCatalogueIdArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedCatalogueIdArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}

uint32_t CMDC_Urlg_Get_ReqNeedLocationIdArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedLocationIdArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}

uint32_t CMDC_Urlg_Get_ReqNeedLocaleArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedLocaleArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}



