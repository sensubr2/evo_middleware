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

#include <stdint.h>
#include <string.h>
#include <strings.h>

#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_hep_property.h"
#include "system_common.h"

#include "test_cmdc_bb_common.h"

#include "test_cmdc_bb_mappings.h"

#define TEST_NUM_ARRAY_ELEM(a)  (sizeof(a)/sizeof(a[0]))
#define TEST_MAX_NUM_OBJECTS     66            /**< Need to be update when new map gets added. */
#define TEST_MAX_NUM_SUB_OBJECTS 62            /**< Need to be update when new map gets added. */
/* 18.03 - rootType is string */
#define TEST_MAX_NUM_STRING_ENUM_MAP  173      /**< Need to be update when new map gets added. */
#define TEST_MAX_NUM_SYSLOC_PROPERTIES 6       /**< Need to be update when new map gets added. */
/**********************************************************************************
                                PROPERTY MAPPINGS
**********************************************************************************/

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_classification_props[] =
{
    {
        CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"classificationId"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"type"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"rootType"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"cname"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"description"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_I_PARENTALRATING",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"parentalrating"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"media"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"leaf"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"adult"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"hidden"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_B_HAS_CONTENT,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_B_HAS_CONTENT",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"hasContent"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"default"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_I_SORT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"sort"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_FILTERS,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_FILTERS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"displayName"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_BARKER_URL,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_BARKER_URL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"barkerURL"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"shortName"
    },
        {
        CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"softKeyName"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"parentClassificationId"
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_KEY,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"id"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"rengAttributes"
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"sortDirection"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_media_props[] =
{
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"classification"
    },
    {
        CMDC_API_PROPERTY_MEDIA_S_URI,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"uri"
    },
    {
        CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"mimeType"
    },
    {
        CMDC_API_PROPERTY_MEDIA_B_ADULT,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_B_ADULT",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"adult"
    },
    {
        CMDC_API_PROPERTY_MEDIA_OBJECT_EXTENDED_PARENTAL_RATING,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_OBJECT_EXTENDED_PARENTAL_RATING",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"parentalRating"
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_HEIGHT,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_I_HEIGHT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"height"
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_WIDTH,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_I_WIDTH",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"width"
    }
};


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_content_props[] =
{
    {
        CMDC_API_PROPERTY_CONTENT_I_TYPE,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_I_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"type"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_ADULT,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_ADULT",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"adult"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_SOURCE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"source"
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"parentalRating"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_URI,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"uri"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_TITLE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_TITLE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"title"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SCORE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_SCORE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"score"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_GENRE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_GENRE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"genres"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_LOCATOR",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"locator"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_SERIES_ID",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"seriesId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DURATION,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_DURATION",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"duration"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"mixSource"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"groupType"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"episodeTitle"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"seasonNumber"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"episodeNumber"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"mixContentId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_CHANNEL_LOGO_URL,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_CHANNEL_LOGO_URL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"channelLogoUrl"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfMembers"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"collapsingLocator"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"broadcastDateTime"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_BROADCAST_LOGO_URL,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_BROADCAST_LOGO_URL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"broadcasterLogoUrl"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"parentGroupId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"userNibbles"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"seriesIdExpiry"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"channel"
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"media"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"eventId"
    },

    {
        CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_FLAGS",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"ndsDrmFlags"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_HDCP,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_HDCP",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"hdcp"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"synopsis"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_STAR_RATING",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"starRating"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"audioType"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"macrovision"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"aspectRatio"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"videoFormat"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_BROADCASTER,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_BROADCASTER",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"broadcaster"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSTIME_END_AVAILABILITY,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSTIME_END_AVAILABILITY",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"endAvailability"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"copyProtection"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"productionYear"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"audioLanguages"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"audioDescription"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"subtitleLanguages"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"productionLocation"
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT_CREDIT,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_OBJECT_CREDIT",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"credit"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"shortSynopsis"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"longSynopsis"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"marketingMsg"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_CATCH_UP,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_CATCH_UP",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isCatchUp"
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"relatedMaterial"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_KEYWORDS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_KEYWORDS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"keywords"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"awardsInfo"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"criticsReview"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"id"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"instanceId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t*)"idExpiry"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"subtitlesHardHearing"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"orderNum"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"usage"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"sortTitle"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_PROVIDER,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_S_PROVIDER",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"provider"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_PROVIDER_GROUP_ID,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_S_PROVIDER_GROUP_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"providerGroupIds"
    },

    {
        CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t*)"exhibitionDateTime"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SERIES_DISPLAY_STRING,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_S_SERIES_DISPLAY_STRING",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"seriesDisplayString"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_EPISODE_DISPLAY_STRING,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_S_EPISODE_DISPLAY_STRING",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"episodeDisplayString"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"deliveryTypes"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SHOW_DISPLAY_STRING,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_S_SHOW_DISPLAY_STRING",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"showDisplayString"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_LIVE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_LIVE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"live"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"classifications"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_PUSH_ID",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"pushId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"pushIdExpiry"
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"recordingId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SIMPLE_ACCESS_URL,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_SIMPLE_ACCESS_URL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"simpleAccessUrl"
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT_OPERATOR_SPECIFIC_DATA,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_OBJECT_OPERATOR_SPECIFIC_DATA",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"operatorSpecificData"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_FIRST_RUN,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_FIRST_RUN",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"firstRun"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"restartAvailable"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"catchUpAvailable"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_CDVR_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_CDVR_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"cdrAvailable"
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_EMI,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_EMI",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"emi"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_ICT,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_ICT",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"ict"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_SERVICE_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_SERVICE_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"serviceId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_B_HAS_CHAPTERS,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_B_HAS_CHAPTERS",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"hasChapters"
    },
    {
        CMDC_API_PROPERTY_CONTENT_S_STREAMING_POLICY,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_S_STREAMING_POLICY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"streamingPolicy"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_credit_props[] =
{
    {
        CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"classification"
    },
    {
        CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"personTitle"
    },
    {
        CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"personGivenName"
    },
    {
        CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"personFamilyName"
    },
    {
        CMDC_API_PROPERTY_CREDIT_S_ORGANISATION,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_S_ORGANISATION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"organisation"
    },
    {
        CMDC_API_PROPERTY_CREDIT_OBJECT_MEDIA,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_OBJECT_MEDIA",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"media"
    },
    {
        CMDC_API_PROPERTY_CREDIT_OBJECT_RELATED_MATERIAL,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_OBJECT_RELATED_MATERIAL",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"relatedMaterial"
    },
    {
        CMDC_API_PROPERTY_CREDIT_S_CONTRIBUTOR_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_S_CONTRIBUTOR_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"contributorId"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_material_props[] =
{
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"classification"
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_I_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"type"
    },
    {
        CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"id"
    },
    {
        CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"instanceId"
    },
    {
        CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"otherIdentifier"
    },
    {
        CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"classification"
    }
};

#if 0
static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_abr_nds_delivery_props[] =
{
    {
        CMDC_API_PROPERTY_ABR_NDS_DELIVERY_S_URI,
        (uint8_t *)"CMDC_API_PROPERTY_ABR_NDS_DELIVERY_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"uri"
    },
    {
        CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"restartType"
    },
    {
        CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_WINDOW,
        (uint8_t *)"CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_WINDOW",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"restartWindow"
    },
};
#endif

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_service_delivery_props[] =
{
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"type"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"uri"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"mode"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"restartType"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_WINDOW,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_WINDOW",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"restartWindow"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"addrType"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_S_GROUP_ADDR,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_S_GROUP_ADDR",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"groupAddr"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_S_SOURCE_ADDR,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_S_SOURCE_ADDR",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"sourceAddr"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_PORT,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_PORT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"port"
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_S_EXTERNAL_SERVICE_ID,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_S_EXTERNAL_SERVICE_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"externalServiceId"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_content_instance_delivery_props[] =
{
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"instanceId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"uri"
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"deliveryType"
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"physicalContentId"
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"keyfileUrl"
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER64,
        (uint8_t *)"fileSize"
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"drmToken"

    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"drmFree"
    }
};


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_genre_props[] =
{
    {
        CMDC_API_PROPERTY_SERVICE_GENRE_I_ID,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_GENRE_I_ID",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"id"
    },
    {
        CMDC_API_PROPERTY_SERVICE_GENRE_S_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_GENRE_S_TYPE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"type"
    },
};


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_service_props[] =
{
    {
        CMDC_API_PROPERTY_SERVICE_S_ID,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_S_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"id"
    },
    {
        CMDC_API_PROPERTY_SERVICE_S_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_S_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"name"
    },
    {
        CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"description"
    },
    {
        CMDC_API_PROPERTY_SERVICE_S_PROVIDER,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_S_PROVIDER",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"provider"
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"logicalChannelNumber"
    },
    {
        CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"channel"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"runningStatus"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"drmProtected"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"scheduleAvailable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"nowNextAvailable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_HIDDEN,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_HIDDEN",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"hidden"
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"recordControl"
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"replayControl"
    },
    {
        CMDC_API_PROPERTY_SERVICE_S_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_S_TYPE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"type"
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"media"
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"genre"
    },
#if 0
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT_ABR_NDS_DELIVERY,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_OBJECT_ABR_NDS_DELIVERY",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"abrNdsDelivery"
    },
#endif
    {
        CMDC_API_PROPERTY_SERVICE_SYSLNG_COUNTRY_OF_ORIGIN,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_SYSLNG_COUNTRY_OF_ORIGIN",
        TEST_CMDC_PROPERTY_TYPE_SYSLANG,
        (uint8_t *)"countryOfOrigin"
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_OFFER_IDS,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_I_OFFER_IDS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"offerIdList"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_CATCHUP_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_CATCHUP_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"catchupAvailable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_VOD_STORE_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_VOD_STORE_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"storeAvailable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_RELATED_RECOMMENDATIONS_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_RELATED_RECOMMENDATIONS_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"relatedRecommendationsAvailable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_RESTART_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_RESTART_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"restartAvailable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_CDVR_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_CDVR_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"cdvrAvailable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_ADULT,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_ADULT",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"adult"
    },
    {
        CMDC_API_PROPERTY_SERVICE_S_STREAMING_POLICY,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_S_STREAMING_POLICY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"streamingPolicy"
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT_RELATED_MATERIAL,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_OBJECT_RELATED_MATERIAL",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"relatedMaterial"
    },
    {
        CMDC_API_PROPERTY_SERVICE_S_SERVICE_EQUIVALENCE_KEY,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_S_SERVICE_EQUIVALENCE_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"serviceEquivalenceKey"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_IS_PLAYABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_IS_PLAYABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isPlayable"
    },
    {
        CMDC_API_PROPERTY_SERVICE_B_IS_TIMESHIFT_AVAILABLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_B_IS_TIMESHIFT_AVAILABLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"timeShiftAvailable"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_nds_drm_flags_props[] =
{
    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isIppv"
    },
    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV ,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV ",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isOppv"
    },
    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION ,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION ",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isSubscription"
    },
    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isDrmFree"
    },

    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER64,
        (uint8_t *)"price"
    },
    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"currencySymbol"
    },

    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isIsu"
    },
    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME ,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME ",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"lastOfferEndDateTime"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isBundle"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER64,
        (uint8_t*)"price"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"currencySymbol"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"isIppv"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"isOppv"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"isSubscription"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"isDrmFree"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"hasFecm"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isIsu"
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"rentalDuration"
    },
    {
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"rentalDuration"
    },

    /* Service NDS DRM Attributes */

    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_IPPV,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_IPPV",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isIppv"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_OPPV ,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_OPPV ",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isOppv"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION ,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION ",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isSubscription"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_DRM_FREE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isDrmFree"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_HAS_FECM,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_HAS_FECM",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t*)"hasFecm"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_I64_PRICE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_I64_PRICE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER64,
        (uint8_t *)"price"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"currencySymbol"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_ISU,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_ISU",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isIsu"
    },
    {
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_BUNDLE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_BUNDLE",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isBundle"
    },
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_offer_props[] =
{
    {
        CMDC_API_PROPERTY_OFFER_I_ID,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_I_ID",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"id"
    },
    {
        CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"startDateTime"
    },
    {
        CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"expiryDateTime"
    },
    {
        CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"plannerRetention"
    },
    {
        CMDC_API_PROPERTY_OFFER_S_DESCRIPTION,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_S_DESCRIPTION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"description"
    },
    {
        CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"offerPayload"
    },
    {
        CMDC_API_PROPERTY_OFFER_I_OFFER_PAYLOAD_SIZE,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_I_OFFER_PAYLOAD_SIZE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"offerPayloadSize"
    },
    {
        CMDC_API_PROPERTY_OFFER_S_LOCATOR,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_S_LOCATOR",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"locator"
    },
    {
        CMDC_API_PROPERTY_OFFER_S_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_S_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"offerName"
    },
    {
        CMDC_API_PROPERTY_OFFER_I_PRIORITY,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_I_PRIORITY",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"priority"
    },
    {
        CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"lastBuyDateTime"
    },
    {
        CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS,
        (uint8_t *)"CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"purchaseOptions"
    }

};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_purchaseOptions_props[] =
{

    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"offerCookie"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_OFFER_ID,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_OFFER_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"offerId"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_B_IS_AUTHORIZED,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_B_IS_AUTHORIZED",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isAuthorized"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"purchaseOption"
    }

};
#if 0
static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_purchaseInfo_props[] =
{

    {
        CMDC_HEP_API_PROPERTY_PURCHASE_INFO_S_OFFER_ID,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_INFO_S_OFFER_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"offerId"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_INFO_B_IS_AUTHORIZED,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_INFO_B_IS_AUTHORIZED",
        TEST_CMDC_PROPERTY_TYPE_BOOLEAN,
        (uint8_t *)"isAuthorized"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_INFO_OBJECT_PURCHASE_OPTION,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_INFO_OBJECT_PURCHASE_OPTION",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"purchaseOption"
    }

};
#endif
static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_purchaseOption_props[] =
{

    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"uid"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"description"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"messageRef"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_OFFERID,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_OFFERID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"offerId"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"listedPrice"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_CURRENCY,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_CURRENCY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"currency"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_BUNDLE_RESELECT,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_BUNDLE_RESELECT",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"bundleReselect"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_SWAP_OFFER,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_SWAP_OFFER",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"swapOffer"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_MONETARY,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_MONETARY",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"monetary"
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_NEW_BUNDLE,
        (uint8_t *)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_NEW_BUNDLE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"newBundle"
    }


};
#if 0
static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_offerproperty_props[] =
{
    {
        CMDC_API_PROPERTY_OFFERPROPERTY_S_ID,
        (uint8_t *)"CMDC_API_PROPERTY_OFFERPROPERTY_S_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        {.string = (uint8_t *)""},
        (uint8_t *)"id"
    },
    {
        CMDC_API_PROPERTY_OFFERPROPERTY_UC_OFFER_PAYLOAD,
        (uint8_t *)"CMDC_API_PROPERTY_OFFERPROPERTY_UC_OFFER_PAYLOAD",
        TEST_CMDC_PROPERTY_TYPE_BIN,
        {.string = (uint8_t *)""},
        (uint8_t *)"offerPayload"
    },
    {
        CMDC_API_PROPERTY_OFFERPROPERTY_S_PHYSICAL_CONTENT_ID,
        (uint8_t *)"CMDC_API_PROPERTY_OFFERPROPERTY_S_PHYSICAL_CONTENT_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        {.string = (uint8_t *)""},
        (uint8_t *)"physicalContentId"
    },
    {
        CMDC_API_PROPERTY_OFFERPROPERTY_S_KEY_FILE_URL,
        (uint8_t *)"CMDC_API_PROPERTY_OFFERPROPERTY_S_KEY_FILE_URL",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        {.string = (uint8_t *)""},
        (uint8_t *)"keyFileUrl"
    },
    {
        CMDC_API_PROPERTY_OFFERPROPERTY_OBJECT_CONTENT_INSTANCE_DELIVERY,
        (uint8_t *)"CMDC_API_PROPERTY_OFFERPROPERTY_OBJECT_CONTENT_INSTANCE_DELIVERY",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        {0U},
        (uint8_t *)"contentInstanceDelivery"
    },
};
#endif


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_time_offset_props[] =
{
    {
        CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY,
        (uint8_t *)"CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"country"
    },
    {
        CMDC_API_PROPERTY_TIME_OFFSET_I_COUNTRY_REGION,
        (uint8_t *)"CMDC_API_PROPERTY_TIME_OFFSET_I_COUNTRY_REGION",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"countryRegion"
    },
    {
        CMDC_API_PROPERTY_TIME_OFFSET_I_LOCAL_TIME_OFFSET,
        (uint8_t *)"CMDC_API_PROPERTY_TIME_OFFSET_I_LOCAL_TIME_OFFSET",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"localTimeOffset"
    },
    {
        CMDC_API_PROPERTY_TIME_OFFSET_SYSTIME_TIME_OF_CHANGE,
        (uint8_t *)"CMDC_API_PROPERTY_TIME_OFFSET_SYSTIME_TIME_OF_CHANGE",
        TEST_CMDC_PROPERTY_TYPE_SYSTIME,
        (uint8_t *)"timeOfChange"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_suggestions_props[] =
{
    {
        CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS,
        (uint8_t*)"CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"letters"
    },
    {
        CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD,
        (uint8_t *)"CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"keywords"
    },
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_keywords_props[] =
{
    {
        CMDC_API_PROPERTY_KEYWORD_S_KEY,
        (uint8_t*)"CMDC_API_PROPERTY_KEYWORD_S_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"key"
    },
    {
        CMDC_API_PROPERTY_KEYWORD_I_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_KEYWORD_I_VALUE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"intValue"
    },
};


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_facet_props[] =
{
    {
        CMDC_API_PROPERTY_FACET_OBJECT_SOURCE_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_SOURCE_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"source"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_CHANNEL_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_CHANNEL_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"channel"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_BROADCASTER_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_BROADCASTER_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"broadcaster"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_GENRE_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_GENRE_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"genre"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_PRICE_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_PRICE_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"price"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"videoFormat"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_BROADCAST_DATETIME_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_BROADCAST_DATETIME_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"broadcastDateTime"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_AUDIO_LANGUAGE_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_AUDIO_LANGUAGE_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"audioLanguage"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_PROVIDER_GROUP_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_PROVIDER_GROUP_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"providerGroup"
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t*)"text"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_sourceFacet_props[] =
{
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_channelFacet_props[] =
{
    {
        CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL,
        (uint8_t *)"CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_broadcasterFacet_props[] =
{
    {
        CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_S_BROADCASTER,
        (uint8_t *)"CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_S_BROADCASTER",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_genreFacet_props[] =
{
    {
        CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE,
        (uint8_t *)"CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_GENRE_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_GENRE_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_priceFacet_props[] =
{
    {
        CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_videoFormatFacet_props[] =
{
    {
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
        (uint8_t *)"CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_broadcastDateTimeFacet_props[] =
{
    {
        CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME,
        (uint8_t *)"CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_audioLanguageFacet_props[] =
{
    {
        CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE,
        (uint8_t *)"CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE",
        TEST_CMDC_PROPERTY_TYPE_SYSLANG,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_providerGroupFacet_props[] =
{
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_S_PROVIDER_GROUP,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_S_PROVIDER_GROUP",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_provider_group_props[] =
{
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_S_ID,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_S_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"id"
    },
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_S_PARENT_PROVIDER_GROUP_ID,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_S_PARENT_PROVIDER_GROUP_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"parentProviderGroupId"
    },
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_S_NAME,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_S_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"name"
    },
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_S_DESCRIPTION,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_S_DESCRIPTION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"description"
    },
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT_MEDIA,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT_MEDIA",
        TEST_CMDC_PROPERTY_TYPE_OBJECT,
        (uint8_t *)"media"
    },
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_S_LOCATOR,
        (uint8_t *)"CMDC_API_PROPERTY_PROVIDER_GROUP_S_LOCATOR",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"locator"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_extended_parental_rating_props[]=
{
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"scheme"
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING,
        (uint8_t *)"CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"rating"
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES,
        (uint8_t *)"CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"advisories"
    }
};


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_operator_specific_props[] =
{
    {
        CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE,
        (uint8_t*)"CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"namespace"
    },
    {
        CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_DATA,
        (uint8_t*)"CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_DATA",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"data"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_market_target_props[] =
{
    {
        CMDC_API_PROPERTY_MARKETING_TARGET_S_ID,
        (uint8_t*)"CMDC_API_PROPERTY_MARKETING_TARGET_S_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"id"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_extended_description_props[] =
{
    {
        CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY,
        (uint8_t*)"CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"key"
    },
    {
        CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_VALUE,
        (uint8_t*)"CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_VALUE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"stringValue"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_oob_tunnel_props[] =
    {
        {
            CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,
            (uint8_t*)"CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"usage"
        },
        {
            CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE,
            (uint8_t*)"CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"mode"
        },
        {
            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS,
            (uint8_t*)"CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS",
            TEST_CMDC_PROPERTY_TYPE_OBJECT,
            (uint8_t*)"srcAddress"
        },
        {
            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS,
            (uint8_t*)"CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS",
            TEST_CMDC_PROPERTY_TYPE_OBJECT,
            (uint8_t*)"dstaddress"
        },
        {
            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_TABLES,
            (uint8_t*)"CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_TABLES",
            TEST_CMDC_PROPERTY_TYPE_OBJECT,
            (uint8_t*)"tables"
        }
    };

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_oob_tunnel_srcAddress_props[] =
{
    {
        CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE,
        (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"addressType"
    },
    {
        CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS,
        (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"address"
    },
    {
        CMDC_API_PROPERTY_IPADDRESS_I_PORT,
        (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_I_PORT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"port"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_oob_tunnel_dstAddress_props[] =
{
    {
        CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE,
        (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"addressType"
    },
    {
        CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS,
        (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"address"
    },
    {
        CMDC_API_PROPERTY_IPADDRESS_I_PORT,
        (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_I_PORT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"port"
    }
};

    static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_table_props[] =
    {
        {
            CMDC_API_PROPERTY_MPEGTABLE_I_ID,
            (uint8_t*)"CMDC_API_PROPERTY_MPEGTABLE_I_ID",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"id"
        },
        {
            CMDC_API_PROPERTY_MPEGTABLE_I_PID,
            (uint8_t*)"CMDC_API_PROPERTY_MPEGTABLE_I_PID",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"pid"
        }
    };

static const TEST_CMDC_PROPERTY_MAP f_test_related_service_props[] =
{
    {
        CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID,
        (uint8_t*)"CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"serviceId"
    },
    {
        CMDC_API_PROPERTY_RELATED_SERVICE_S_CLASSIFICATION_KEY,
        (uint8_t*)"CMDC_API_PROPERTY_RELATED_SERVICE_S_CLASSIFICATION_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"classification"
    },
    {
        CMDC_API_PROPERTY_RELATED_SERVICE_S_PAYLOAD,
        (uint8_t*)"CMDC_API_PROPERTY_RELATED_SERVICE_S_PAYLOAD",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"payload"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_region_props[] =
{
    {
        CMDC_API_PROPERTY_REGION_S_CATALOGUE_ID,
        (uint8_t*)"CMDC_API_PROPERTY_REGION_S_CATALOGUE_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"catalogueId"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_status_props[] =
{
    {
        CMDC_API_PROPERTY_STATUS_I_CMDC,
        (uint8_t*)"CMDC_API_PROPERTY_STATUS_I_CMDC",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"cmdc"
    },
    {
        CMDC_API_PROPERTY_STATUS_I_TWC,
        (uint8_t*)"CMDC_API_PROPERTY_STATUS_I_TWC",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"twc"
    }
};


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_onDemand_server_props[] =
{
    {
        CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE,
        (uint8_t*)"CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"type"
    },
    {
        CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI,
        (uint8_t*)"CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"uri"
    },
    {
        CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TIMEOUT,
        (uint8_t*)"CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TIMEOUT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"timeout"
    },
    {
        CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_RETRIES,
        (uint8_t*)"CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_RETRIES",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"retries"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_textFacet_props[] =
{
    {
        CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT,
        (uint8_t *)"CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"textKey"
    },
    {
        CMDC_API_PROPERTY_TEXT_FACET_VALUE_I_NUM_OF_TEXT,
        (uint8_t *)"CMDC_API_PROPERTY_TEXT_FACET_VALUE_I_NUM_OF_TEXT",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfText"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_starRatings_props[] =
{
    {
        CMDC_API_PROPERTY_STAR_RATINGS_S_KEY,
        (uint8_t*)"CMDC_API_PROPERTY_STAR_RATINGS_S_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"key"
    },
    {
        CMDC_API_PROPERTY_STAR_RATINGS_I_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_STAR_RATINGS_I_VALUE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"value"
    },
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_caParameter_props[] =
{
    {
        CMDC_API_PROPERTY_CA_PARAMETER_S_KEY,
        (uint8_t*)"CMDC_API_PROPERTY_CA_PARAMETER_S_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"key"
    },
    {
        CMDC_API_PROPERTY_CA_PARAMETER_S_VALUE,
        (uint8_t *)"CMDC_API_PROPERTY_CA_PARAMETER_S_VALUE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"value"
    },
};


static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_groupReference_props[] =
{
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE,
        (uint8_t*)"CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"groupType"
    },
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID,
        (uint8_t *)"CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID",
        TEST_CMDC_PROPERTY_TYPE_SYSLOC,
        (uint8_t *)"groupId"
    },
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_serviceIdFacet_props[] =
{
    {
        CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_S_SERVICE_ID,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_S_SERVICE_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"keyValue"
    },
    {
        CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_I_NUM_OF_CONTENTS,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_I_NUM_OF_CONTENTS",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t *)"numOfContents"
    }
};

static const TEST_CMDC_PROPERTY_MAP f_test_cmdc_chapter_props[] =
{
    {
        CMDC_API_PROPERTY_CHAPTER_S_LOCATION,
        (uint8_t *)"CMDC_API_PROPERTY_CHAPTER_S_LOCATION",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"location"
    },
    {
        CMDC_API_PROPERTY_CHAPTER_S_HEADING,
        (uint8_t *)"CMDC_API_PROPERTY_CHAPTER_S_HEADING",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t *)"heading"
    }
};

/**********************************************************************************
                                OBJECT MAPPINGS
**********************************************************************************/

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_list_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,      /* Object ID*/
    (uint8_t*)"CONTENT_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_CONTENT,           /* Object ID*/
    (uint8_t*)"CONTENT",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/Content.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"Content",                                /* XML tag for object */
    {                                        /* unique property details */
        CMDC_API_PROPERTY_CONTENT_S_URI,     /* prop_id */
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,      /* prop type */
        (uint8_t*)"uri"    /* key for CFG put into tag field. */
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_content_props               /* list of properties */
    }
};


static const TEST_CMDC_OBJECT_MAP f_test_cmdc_media_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_MEDIA,           /* Object ID*/
    (uint8_t*)"MEDIA",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/Media.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"Media",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_MEDIA_S_URI,
        (uint8_t*)"CMDC_API_PROPERTY_MEDIA_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"uri"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_media_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_media_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_ndsdrmflags_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_NDS_DRM_ATTRIBUTES,           /* Object ID*/
    (uint8_t*)"NDSDRMFLAGS",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/ContentNDSDRMAttributes.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"ContentNDSDRMAttributes",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE,
        (uint8_t*)"CMDC_API_PROPERTY_NDS_DRM_FLAGS_I64_PRICE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER64,
        (uint8_t*)"price"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_nds_drm_flags_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_nds_drm_flags_props               /* list of properties */
    }
};
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_credit_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_CREDIT,           /* Object ID*/
    (uint8_t*)"CREDIT",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/Credit.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"Credit",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE,
        (uint8_t*)"CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"personTitle"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_credit_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_credit_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_classification_list_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST,      /* Object ID*/
    (uint8_t*)"CLASSIFICATION_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_suggestions_list_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_SUGGESTIONS_LIST,      /* Object ID*/
    (uint8_t*)"SUGGESTIONS_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_classification_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_CLASSIFICATION,           /* Object ID*/
    (uint8_t*)"CLASSIFICATION",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/Classification.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"Classification",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_CLASSIFICATION_S_NAME,
        (uint8_t*)"CMDC_API_PROPERTY_CLASSIFICATION_S_NAME",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"cname"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_classification_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_classification_props               /* list of properties */
    }
};
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_offer_ndsdrmflags_obj_map[]=
{
    {
    CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT,           /* Object ID*/
    (uint8_t*)"NDSDRMFLAGS",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/OfferNDSDRMAttributes.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"OfferNDSDRMAttributes",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE,
        (uint8_t*)"CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER64,
        (uint8_t*)"price"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_nds_drm_flags_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_nds_drm_flags_props               /* list of properties */
    }
};
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_offer_list_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_OFFER_LIST,         /* Object ID*/
    (uint8_t*)"OFFER_LIST",                   /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                         /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_purchase_obj_map[]=
{
    {
    CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT   ,           /* Object ID*/
    (uint8_t*)"PURCHASEOPTIONS",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/purchaseOptions.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"purchaseOptions",                                /* XML tag for object */
    {                                                           /* unique property details */
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE,
        (uint8_t*)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"offerCookie"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_purchaseOptions_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_purchaseOptions_props               /* list of properties */
    }
};
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_purchaseOption_obj_map[]=
{
    {
    CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT   ,           /* Object ID*/
    (uint8_t*)"PURCHASEOPT",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/purchaseOption.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"purchaseOption",                                /* XML tag for object */
    {                                                           /* unique property details */
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID,
        (uint8_t*)"CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"uid"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_purchaseOption_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_purchaseOption_props               /* list of properties */
    }
};
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_offer_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_OFFER                    ,           /* Object ID*/
    (uint8_t*)"OFFER",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/Offer.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"Offer",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_OFFER_I_ID,
        (uint8_t*)"CMDC_API_PROPERTY_OFFER_I_ID",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"id"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_offer_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_offer_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_instance_delivery_list_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY_LIST,      /* Object ID*/
    (uint8_t*)"CONTENT_INSTANCE_DELIVERY_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_instance_delivery_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY,      /* Object ID*/
    (uint8_t*)"CONTENT_INSTANCE_DELIVERY",                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/deliveries.xml",           /* XML file name which has the expected response for this object*/
    (uint8_t*)"deliveries",                               /* XML tag for object */
    {   /* unique property details */
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI,
        (uint8_t*)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"uri"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_instance_delivery_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_content_instance_delivery_props               /* list of properties */
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_material_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_MATERIAL,           /* Object ID*/
        (uint8_t*)"MATERIAL",                                /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/Material.xml",                            /* XML file name which has the expected response for this object*/
        (uint8_t*)"material",                                /* XML tag for object */
        {                                      /* unique property details */
            CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE,/*edited by ashu: CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE*/
            (uint8_t*)"CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"classification"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_material_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_material_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_suggestions_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_SUGGESTIONS,           /* Object ID*/
    (uint8_t*)"SUGGESTIONS",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/suggestions.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"suggestions",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS,
        (uint8_t*)"CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"letters"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_suggestions_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_suggestions_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_keywords_obj_map[]=
{
    {
    CMDC_API_PROPERTY_KEYWORD_OBJECT,           /* Object ID*/
    (uint8_t*)"KEYWORDS",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/keywords.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"keywords",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_KEYWORD_S_KEY,
        (uint8_t*)"CMDC_API_PROPERTY_KEYWORD_S_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"key"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_keywords_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_keywords_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_facet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_FACET_OBJECT,                        /* Object ID*/
        (uint8_t*)"FACET",                                     /* Section string for CFG */
        (uint8_t*)"",                                          /* XML file name which has the expected response for this object*/
        (uint8_t*)"",                                          /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_SOURCE_FACET_VALUE_OBJECT,
            (uint8_t*)"CMDC_API_PROPERTY_SOURCE_FACET_VALUE_OBJECT",
            TEST_CMDC_PROPERTY_TYPE_OBJECT,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_facet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_facet_props        /* list of properties */
    }
};


static const TEST_CMDC_OBJECT_MAP f_test_cmdc_SourceFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"SOURCE_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"sourceFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
            (uint8_t*)"CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_sourceFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_sourceFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_ChannelFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"CHANNEL_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"channelFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL,
            (uint8_t*)"CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL",
            TEST_CMDC_PROPERTY_TYPE_SYSLOC,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_channelFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_channelFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_BroadcasterFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"BROADCASTER_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"broadcasterFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_S_BROADCASTER,
            (uint8_t*)"CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_S_BROADCASTER",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_broadcasterFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_broadcasterFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_GenreFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_GENRE_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"GENRE_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"genreFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE,
            (uint8_t*)"CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_genreFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_genreFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_PriceFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_PRICE_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"PRICE_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"priceFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE,
            (uint8_t*)"CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_priceFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_priceFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_VideoFormatFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"VIDEO_FORMAT_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"videoFormatFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
            (uint8_t*)"CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_videoFormatFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_videoFormatFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_BroadcastDateTimeFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"BROADCAST_DATETIME_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"broadcastDateTimeFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME,
            (uint8_t*)"CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME",
            TEST_CMDC_PROPERTY_TYPE_SYSTIME,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_broadcastDateTimeFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_broadcastDateTimeFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_AudioLanguageFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"AUDIO_LANGUAGE_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"audioLanguageFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE,
            (uint8_t*)"CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_audioLanguageFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_audioLanguageFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_ProviderGroupFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"PROVIDER_GROUP_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"providerGroupFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_S_PROVIDER_GROUP,
            (uint8_t*)"CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_S_PROVIDER_GROUP",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_providerGroupFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_providerGroupFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_provider_group_list_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_PROVIDER_GROUP_LIST,      /* Object ID*/
        (uint8_t*)"PROVIDER_GROUP_LIST",                          /* Section string for CFG */
        (uint8_t*)"",
        (uint8_t*)"",
        {                                        /* the content list object is only for the test. it has no properties. */
            0,
            (uint8_t*)"",
            0,
            (uint8_t*)""
        },
        0,
        NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_provider_group_obj_map[]=
{
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT,                 /* Object ID*/
        (uint8_t*)"PROVIDER_GROUP",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/providergroup.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"Providergroup",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_PROVIDER_GROUP_S_LOCATOR,
            (uint8_t*)"CMDC_API_PROPERTY_PROVIDER_GROUP_S_LOCATOR",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"locator"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_provider_group_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_provider_group_props        /* list of properties */
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_extended_parental_rating_obj_map[]=
{
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,       /* Object ID*/
        (uint8_t*)"PARENTAL_RATING",                             /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/extendedparentalrating.xml",  /* XML file name which has the expected response for this object*/
        (uint8_t*)"ParentalRating",                              /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
            (uint8_t*)"CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"scheme"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_extended_parental_rating_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_extended_parental_rating_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_offer_detail_list_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_OFFER_DETAIL_LIST,      /* Object ID*/
    (uint8_t*)"OFFER_DETAIL_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_offer_detail_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_OFFER_DETAIL,           /* Object ID*/
    (uint8_t*)"OFFER_DETAIL",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/suggestions.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"Offer",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_OFFER_I_ID,
        (uint8_t*)"CMDC_API_PROPERTY_OFFER_I_ID",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"id"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_offer_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_offer_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_service_list_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_SERVICE_LIST,      /* Object ID*/
        (uint8_t*)"SERVICE_LIST",                          /* Section string for CFG */
        (uint8_t*)"",
        (uint8_t*)"",
        {                                        /* the content list object is only for the test. it has no properties. */
            0,
            (uint8_t*)"",
            0,
            (uint8_t*)""
        },
        0,
        NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_service_obj_map[]=
{
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,                 /* Object ID*/
        (uint8_t*)"SERVICE",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/serviceList.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"Service",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_SERVICE_S_ID,
            (uint8_t*)"CMDC_API_PROPERTY_SERVICE_S_ID",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"id"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_service_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_service_props        /* list of properties */
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_service_genre_obj_map[]=
{
    {
        CMDC_API_PROPERTY_SERVICE_GENRE_OBJECT,                 /* Object ID*/
        (uint8_t*)"SERVICE_GENRE",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/serviceList.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"genres",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_SERVICE_GENRE_S_TYPE,
            (uint8_t*)"CMDC_API_PROPERTY_SERVICE_GENRE_S_TYPE",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"type"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_genre_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_genre_props        /* list of properties */
    }

};

#if 0
static const TEST_CMDC_OBJECT_MAP f_test_cmdc_abr_nds_delivery_obj_map[]=
{
    {
        CMDC_API_PROPERTY_ABR_NDS_DELIVERY_OBJECT,                 /* Object ID*/
        (uint8_t*)"SERVICE_DELIVERIES",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/serviceList.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"serviceDeliveries",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_ABR_NDS_DELIVERY_S_URI,
            (uint8_t*)"CMDC_API_PROPERTY_ABR_NDS_DELIVERY_S_URI",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"uri"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_abr_nds_delivery_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_abr_nds_delivery_props        /* list of properties */
    }

};
#endif

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_service_delivery_obj_map[]=
{
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT,                 /* Object ID*/
        (uint8_t*)"SERVICE_DELIVERIES",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/serviceList.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"serviceDeliveries",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT,
            (uint8_t*)"CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"uri"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_service_delivery_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_service_delivery_props        /* list of properties */
    }

};


static const TEST_CMDC_OBJECT_MAP f_test_cmdc_operator_specific_obj_map[]=
{
    {
    CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT,           /* Object ID*/
    (uint8_t*)"OPERATOR_SPECIFIC",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/operatorSpecific.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"operatorSpecific",                                /* XML tag for object */
    {
        CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE,
        (uint8_t*)"CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"namespace"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_operator_specific_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_operator_specific_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_market_target_list_obj_map[]=
{
    {
    TEST_CMDC_OBJECT_TYPE_MARKET_TARGET_LIST,      /* Object ID*/
    (uint8_t*)"MARKET_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {/* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_market_target_obj_map[]=
{
    {
    CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT,           /* Object ID*/
    (uint8_t*)"MARKET_TARGET",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/market.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"market",                                /* XML tag for object */
    {
        CMDC_API_PROPERTY_MARKETING_TARGET_S_ID,
        (uint8_t*)"CMDC_API_PROPERTY_MARKETING_TARGET_S_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"id"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_market_target_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_market_target_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_extended_descriptions_obj_map[]=
{
    {
    CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_OBJECT,           /* Object ID*/
    (uint8_t*)"EXTENDED_DESCRIPTION",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/extendeddescription.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"extendedDescriptions",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY,
        (uint8_t*)"CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"key"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_extended_description_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_extended_description_props               /* list of properties */
    }
};


static const TEST_CMDC_OBJECT_MAP f_test_cmdc_oob_tunnel_list_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_OOB_TUNNEL_LIST,      /* Object ID*/
        (uint8_t*)"OOB_TUNNEL_LIST",                 /* Section string for CFG */
        (uint8_t*)"",
        (uint8_t*)"",
        {                                        /* the content list object is only for the test. it has no properties. */
            0,
            (uint8_t*)"",
            0,
            (uint8_t*)""
        },
        0,
        NULL
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_oob_tunnel_obj_map[]=
{
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,                 /* Object ID*/
        (uint8_t*)"OOB_TUNNEL",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/oobTunnels.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"oobTunnels",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,
            (uint8_t*)"CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"usage"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_oob_tunnel_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_oob_tunnel_props        /* list of properties */
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_oob_tunnel_srcAddress_obj_map[]=
{
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS,                 /* Object ID*/
        (uint8_t*)"OOB_TUNNEL_SRCADDRESS",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/oobTunnels.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"srcAddress",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS,
            (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"address"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_oob_tunnel_srcAddress_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_oob_tunnel_srcAddress_props        /* list of properties */
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_oob_tunnel_dstAddress_obj_map[]=
{
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS,                 /* Object ID*/
        (uint8_t*)"OOB_TUNNEL_DSTADDRESS",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/oobTunnels.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"dstaddress",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS,
            (uint8_t*)"CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"address"

        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_oob_tunnel_dstAddress_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_oob_tunnel_dstAddress_props        /* list of properties */
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_oob_tunnel_tables_obj_map[]=
{
    {
        CMDC_API_PROPERTY_MPEGTABLE_OBJECT,                 /* Object ID*/
        (uint8_t*)"OOB_TABLE",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/oobTunnels.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"tables",                               /* XML tag for object */
        {   /* unique property details */
            CMDC_API_PROPERTY_MPEGTABLE_I_ID,
            (uint8_t*)"CMDC_API_PROPERTY_MPEGTABLE_I_ID",
            TEST_CMDC_PROPERTY_TYPE_INTEGER,
            (uint8_t*)"id"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_table_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_table_props        /* list of properties */
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_time_detail_response_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_TIME_DETAIL_RESPONSE,      /* Object ID*/
        (uint8_t*)"TIME_DETAIL_RESPONSE",                 /* Section string for CFG */
        (uint8_t*)"",
        (uint8_t*)"",
        {                                        /* the content list object is only for the test. it has no properties. */
            0,
            (uint8_t*)"",
            0,
            (uint8_t*)""
        },
        0,
        NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_time_offset_obj_map[]=
{
    {
        CMDC_API_PROPERTY_TIME_OFFSET_OBJECT,                 /* Object ID*/
        (uint8_t*)"TIME_OFFSET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/timedetail.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"timeDetail",                               /* XML tag for object */
        {
            CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY,
            (uint8_t *)"CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t *)"country"
    },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_time_offset_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_time_offset_props        /* list of properties */
    }
};


static const TEST_CMDC_OBJECT_MAP f_test_cmdc_service_ndsdrmflags_obj_map[]=
{
    {
    CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_OBJECT,           /* Object ID*/
    (uint8_t*)"NDSDRMFLAGS",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/serviceList.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"serviceNDSDRMAttributes",                                /* XML tag for object */
    {                                      /* unique property details */
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_I64_PRICE,
        (uint8_t*)"CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_I64_PRICE",
        TEST_CMDC_PROPERTY_TYPE_INTEGER64,
        (uint8_t*)"price"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_nds_drm_flags_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_nds_drm_flags_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_related_service_obj_map[]=
{
    {
    CMDC_API_PROPERTY_RELATED_SERVICE_OBJECT,           /* Object ID*/
    (uint8_t*)"RELATED_SERVICE",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/relatedService.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"relatedServices",                                /* XML tag for object */
    {
        CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID,
        (uint8_t*)"CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"serviceId"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_related_service_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_related_service_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_region_list_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_REGION_LIST,      /* Object ID*/
        (uint8_t*)"REGION_LIST",                /* Section string for CFG */
        (uint8_t*)"",
        (uint8_t*)"",
        {                                        /* the content list object is only for the test. it has no properties. */
            0,
            (uint8_t*)"",
            0,
            (uint8_t*)""
        },
        0,
        NULL
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_region_obj_map[]=
{
    {
    CMDC_API_PROPERTY_REGION_OBJECT,           /* Object ID*/
    (uint8_t*)"REGION",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/region.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"region",                                /* XML tag for object */
    {
        CMDC_API_PROPERTY_REGION_S_CATALOGUE_ID,
        (uint8_t*)"CMDC_API_PROPERTY_REGION_S_CATALOGUE_ID",
        TEST_CMDC_PROPERTY_TYPE_STRING,
        (uint8_t*)"catalogueId"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_region_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_region_props               /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_server_status_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_SERVER_STATUS,      /* Object ID*/
        (uint8_t*)"SERVER_STATUS",                /* Section string for CFG */
        (uint8_t*)"",
        (uint8_t*)"",
        {                                        /* the content list object is only for the test. it has no properties. */
            0,
            (uint8_t*)"",
            0,
            (uint8_t*)""
        },
        0,
        NULL
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_status_obj_map[]=
{
    {
    CMDC_API_PROPERTY_STATUS_OBJECT,           /* Object ID*/
    (uint8_t*)"STATUS",                                /* Section string for CFG */
    (uint8_t*)"/NDS/config/XML/status.xml",                            /* XML file name which has the expected response for this object*/
    (uint8_t*)"status",                                /* XML tag for object */
    {
        CMDC_API_PROPERTY_STATUS_I_CMDC,
        (uint8_t*)"CMDC_API_PROPERTY_STATUS_I_CMDC",
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        (uint8_t*)"cmdc"
    },
    (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_status_props),  /* number of properties */
    (TEST_CMDC_PROPERTY_MAP*)&f_test_status_props               /* list of properties */
    }
};



static const TEST_CMDC_OBJECT_MAP f_test_cmdc_onDemand_server_obj_map[]=
{
    {
        CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT,                 /* Object ID*/
        (uint8_t*)"ONDEMAND_SERVER",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/oobTunnels.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"onDemandServer",                               /* XML tag for object */
        {
            CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI,
            (uint8_t*)"CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"uri"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_onDemand_server_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_onDemand_server_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_TextFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_TEXT_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"TEXT_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"textFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT,
            (uint8_t*)"CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"textKey"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_textFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_textFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_recmnd_key_list_obj_map[]=
{
    {
    CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,      /* Object ID*/
    (uint8_t*)"CONTENT_RECMD_KEY_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_recmnd_content_obj_map[]=
{
    {
    CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,      /* Object ID*/
    (uint8_t*)"CONTENT_RECMND_CONTENT",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_recmnd_stnd_list_obj_map[]=
{
    {
    CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT,      /* Object ID*/
    (uint8_t*)"CONTENT_RECMD_STND_LIST",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_content_recmnd_stnd_obj_map[]=
{
    {
    CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_CONTENTS,      /* Object ID*/
    (uint8_t*)"RECMND_STD_CONTENT",                          /* Section string for CFG */
    (uint8_t*)"",
    (uint8_t*)"",
    {                                        /* the content list object is only for the test. it has no properties. */
        0,
        (uint8_t*)"",
        0,
        (uint8_t*)""
    },
    0,
    NULL
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_star_ratings_obj_map[]=
{
    {
        CMDC_API_PROPERTY_STAR_RATINGS_OBJECT,                   /* Object ID*/
        (uint8_t*)"STAR_RATING",                                /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/starRatings.xml",             /* XML file name which has the expected response for this object*/
        (uint8_t*)"starRatings",                                /* XML tag for object */
        {
            CMDC_API_PROPERTY_STAR_RATINGS_S_KEY,
            (uint8_t*)"CMDC_API_PROPERTY_STAR_RATINGS_S_KEY",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"key"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_starRatings_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_starRatings_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_caParameter_obj_map[]=
{
    {
        CMDC_API_PROPERTY_CA_PARAMETER_OBJECT,                   /* Object ID*/
        (uint8_t*)"CAPARAMETER",                                /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/caParameter.xml",             /* XML file name which has the expected response for this object*/
        (uint8_t*)"caParameter",                                /* XML tag for object */
        {
            CMDC_API_PROPERTY_CA_PARAMETER_S_KEY,
            (uint8_t*)"CMDC_API_PROPERTY_CA_PARAMETER_S_KEY",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"key"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_caParameter_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_caParameter_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_groupReference_obj_map[]=
{
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_OBJECT,                   /* Object ID*/
        (uint8_t*)"GROUPREFERENCE",                                /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/groupReference.xml",             /* XML file name which has the expected response for this object*/
        (uint8_t*)"groupReference",                                /* XML tag for object */
        {
            CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID,
            (uint8_t*)"CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID",
            TEST_CMDC_PROPERTY_TYPE_SYSLOC,
            (uint8_t*)"groupId"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_groupReference_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_groupReference_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_serviceIdFacet_obj_map[] =
{
    {
        CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_OBJECT,           /* Object ID*/
        (uint8_t*)"SERVICEID_FACET",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/FacetValues.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"serviceIdFacetValues",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_S_SERVICE_ID,
            (uint8_t*)"CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_S_SERVICE_ID",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"keyValue"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_serviceIdFacet_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_serviceIdFacet_props        /* list of properties */
    }
};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_chapter_list_obj_map[]=
{
    {
        TEST_CMDC_OBJECT_TYPE_CHAPTER,      /* Object ID*/
        (uint8_t*)"CHAPTER_LIST",                /* Section string for CFG */
        (uint8_t*)"",
        (uint8_t*)"",
        {                                        /* the content list object is only for the test. it has no properties. */
            0,
            (uint8_t*)"",
            0,
            (uint8_t*)""
        },
        0,
        NULL
    }

};

static const TEST_CMDC_OBJECT_MAP f_test_cmdc_chapter_obj_map[] =
{
    {
        CMDC_API_PROPERTY_CHAPTER_OBJECT,           /* Object ID*/
        (uint8_t*)"CHAPTER",                              /* Section string for CFG */
        (uint8_t*)"/NDS/config/XML/chapter.xml",           /* XML file name which has the expected response for this object*/
        (uint8_t*)"chapter",                         /* XML tag for object */
        {                                                      /* unique property details */
            CMDC_API_PROPERTY_CHAPTER_S_LOCATION,
            (uint8_t*)"CMDC_API_PROPERTY_CHAPTER_S_LOCATION",
            TEST_CMDC_PROPERTY_TYPE_STRING,
            (uint8_t*)"location"
        },
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_chapter_props),  /* number of properties */
        (TEST_CMDC_PROPERTY_MAP*)&f_test_cmdc_chapter_props        /* list of properties */
    }
};

/*
* Similarly for all types of objects
*/

/**********************************************************************************
                                LIST OF OBEJCTS
**********************************************************************************/
static const TEST_CMDC_OBJECT_MAP* f_test_cmdc_object_list[TEST_MAX_NUM_OBJECTS]=
{
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_media_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_ndsdrmflags_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_credit_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_classification_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_classification_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_offer_ndsdrmflags_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_suggestions_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_keywords_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_suggestions_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_offer_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_offer_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_instance_delivery_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_instance_delivery_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_material_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_facet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_SourceFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_ChannelFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_BroadcasterFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_GenreFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_PriceFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_VideoFormatFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_BroadcastDateTimeFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_AudioLanguageFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_ProviderGroupFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_provider_group_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_provider_group_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_extended_parental_rating_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_service_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_service_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_service_genre_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_service_delivery_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_operator_specific_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_market_target_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_market_target_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_extended_descriptions_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_oob_tunnel_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_oob_tunnel_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_oob_tunnel_srcAddress_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_oob_tunnel_dstAddress_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_oob_tunnel_tables_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_service_ndsdrmflags_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_related_service_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_region_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_region_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_server_status_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_status_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_onDemand_server_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_time_detail_response_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_time_offset_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_TextFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_recmnd_key_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_recmnd_content_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_recmnd_stnd_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_content_recmnd_stnd_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_purchase_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_purchaseOption_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_star_ratings_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_caParameter_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_groupReference_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_serviceIdFacet_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_chapter_list_obj_map,
    (TEST_CMDC_OBJECT_MAP*)&f_test_cmdc_chapter_obj_map,
    NULL
    /* ... etc for all object types */
};
static const TEST_CMDC_SUB_OBJECT_MAP f_test_cmdc_sub_objects[TEST_MAX_NUM_SUB_OBJECTS]=
{
    {
        TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_CREDIT_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_CREDIT
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_MATERIAL_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL
    },
    {
        TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST,
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA
    },
    {
        CMDC_API_PROPERTY_CREDIT_OBJECT,
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        CMDC_API_PROPERTY_CREDIT_OBJECT_MEDIA
    },
    {
        TEST_CMDC_OBJECT_TYPE_SUGGESTIONS,
        CMDC_API_PROPERTY_KEYWORD_OBJECT,
        CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD
    },
    {
        TEST_CMDC_OBJECT_TYPE_SUGGESTIONS_LIST,
        CMDC_API_PROPERTY_SUGGESTION_OBJECT,
        CMDC_API_PROPERTY_SUGGESTION_OBJECT
    },
    {
        TEST_CMDC_OBJECT_TYPE_OFFER_LIST,
        CMDC_API_PROPERTY_OFFER_OBJECT,
        CMDC_API_PROPERTY_OFFER_OBJECT
    },
    {
        CMDC_API_PROPERTY_OFFER_OBJECT,
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT,
        CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES
    },
    {
        TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY_LIST,
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT,
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_SOURCE_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_CHANNEL_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_BROADCASTER_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_GENRE_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_GENRE_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_PRICE_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_PRICE_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_BROADCAST_DATETIME_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_AUDIO_LANGUAGE_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_PROVIDER_GROUP_FACET_VALUE
    },
    {
        TEST_CMDC_OBJECT_TYPE_PROVIDER_GROUP_LIST,
        CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT,
        CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT
    },
    {
        CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT,
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT_MEDIA
    },
    {
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
        CMDC_API_PROPERTY_MEDIA_OBJECT_EXTENDED_PARENTAL_RATING
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING
    },
    {
        TEST_CMDC_OBJECT_TYPE_SERVICE_LIST,
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_SERVICE_GENRE_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_OPERATOR_SPECIFIC_DATA
    },
    {
        TEST_CMDC_OBJECT_TYPE_MARKET_TARGET_LIST,
        CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT,
        CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION
    },
    {
        TEST_CMDC_OBJECT_TYPE_OOB_TUNNEL_LIST,
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
        CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_OOB_TUNNEL
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS,
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS,
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
        CMDC_API_PROPERTY_MPEGTABLE_OBJECT,
        CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_TABLES
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
        CMDC_API_PROPERTY_MATERIAL_OBJECT,
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_NDS_DRM_ATTRIBUTES
    },
    {
        CMDC_API_PROPERTY_OFFER_OBJECT,
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA
    },
    {
        TEST_CMDC_OBJECT_TYPE_REGION_LIST,
        CMDC_API_PROPERTY_REGION_OBJECT,
        CMDC_API_PROPERTY_REGION_OBJECT
    },
    {
        CMDC_API_PROPERTY_REGION_OBJECT,
        CMDC_API_PROPERTY_RELATED_SERVICE_OBJECT,
        CMDC_API_PROPERTY_REGION_OBJECT_RELATED_SERVICE
    },
    {
        TEST_CMDC_OBJECT_TYPE_SERVER_STATUS,
        CMDC_API_PROPERTY_STATUS_OBJECT,
        CMDC_API_PROPERTY_STATUS_OBJECT
    },
    {
        TEST_CMDC_OBJECT_TYPE_OOB_TUNNEL_LIST,
        CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT,
        CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_ON_DEMAND_SERVER
    },
    {
        TEST_CMDC_OBJECT_TYPE_TIME_DETAIL_RESPONSE,
        CMDC_API_PROPERTY_TIME_OFFSET_OBJECT,
        CMDC_API_PROPERTY_TIME_OFFSET_OBJECT
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_TEXT_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_EXTENDED_PARENTAL_RATING
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_CLASSIFICATION
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_OPERATOR_SPECIFIC_DATA
    },
    {
        CMDC_API_PROPERTY_OFFER_OBJECT,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT,
        CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_STAR_RATINGS_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_STAR_RATINGS
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_CA_PARAMETER_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_CA_PARAMETER
    },
    {
        CMDC_API_PROPERTY_CONTENT_OBJECT,
        CMDC_API_PROPERTY_GROUP_REFERENCE_OBJECT,
        CMDC_API_PROPERTY_CONTENT_OBJECT_PARENT_GROUPS
    },
    {
        CMDC_API_PROPERTY_CREDIT_OBJECT,
        CMDC_API_PROPERTY_MATERIAL_OBJECT,
        CMDC_API_PROPERTY_CREDIT_OBJECT_RELATED_MATERIAL
    },
    {
        CMDC_API_PROPERTY_SERVICE_OBJECT,
        CMDC_API_PROPERTY_MATERIAL_OBJECT,
        CMDC_API_PROPERTY_SERVICE_OBJECT_RELATED_MATERIAL
    },
    {
        CMDC_API_PROPERTY_FACET_OBJECT,
        CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_OBJECT,
        CMDC_API_PROPERTY_FACET_OBJECT_SERVICEID_FACET_VALUE
    },
    {
        TEST_CMDC_OBJECT_TYPE_CHAPTER,
        CMDC_API_PROPERTY_CHAPTER_OBJECT,
        CMDC_API_PROPERTY_CHAPTER_OBJECT
    }
};

static const TEST_CMDC_STRING_ENUM_MAP f_test_cmdc_string_enum_map[TEST_MAX_NUM_STRING_ENUM_MAP]=
{
    {
        CMDC_API_PROPERTY_CONTENT_I_TYPE,
        (uint8_t *)"instance",
        CMDC_API_PB_CONTENT_TYPE_INSTANCE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_TYPE,
        (uint8_t *)"group",
        CMDC_API_PB_CONTENT_TYPE_GROUP
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_TYPE,
        (uint8_t *)"collapsedInstance",
        CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"vod",
        CMDC_API_PB_CONTENT_SOURCE_VOD
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"ltv",
        CMDC_API_PB_CONTENT_SOURCE_LTV
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"widget",
        CMDC_API_PB_CONTENT_SOURCE_WIDGET
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"pdl",
        CMDC_API_PB_CONTENT_SOURCE_PDL
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"xpush",
        CMDC_API_PB_CONTENT_SOURCE_XPUSH
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"pvr",
        CMDC_API_PB_CONTENT_SOURCE_PVR
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1",
        CMDC_API_PB_CONTENT_USAGE_TYPE_TRAILER
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2",
        CMDC_API_PB_CONTENT_USAGE_TYPE_MAIN_FEATURE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
        (uint8_t *)"show",
        CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
        (uint8_t *)"series",
        CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
        (uint8_t *)"presentation",
        CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"no sound",
        CMDC_API_PB_AUDIO_TYPE_NO_SOUND
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"mono",
        CMDC_API_PB_AUDIO_TYPE_MONO
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"stereo",
        CMDC_API_PB_AUDIO_TYPE_STEREO
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"surround",
        CMDC_API_PB_AUDIO_TYPE_SURROUND
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"dolby digital",
        CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"dolby prologic",
        CMDC_API_PB_AUDIO_TYPE_DOLBY_PROLOGIC
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"movie theatre",
        CMDC_API_PB_AUDIO_TYPE_MOVIE_THEATRE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO,
        (uint8_t *)"4:3",
        CMDC_API_PB_ASPECT_RATIO_4_3
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO,
        (uint8_t *)"16:9",
        CMDC_API_PB_ASPECT_RATIO_16_9
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
        (uint8_t *)"sd",
        CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
        (uint8_t *)"hd",
        CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
        (uint8_t *)"3d",
        CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION,
        (uint8_t *)"copy freely",
        CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_FREELY
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION,
        (uint8_t *)"copy no more",
        CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NOMORE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION,
        (uint8_t *)"copy once",
        CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_ONCE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION,
        (uint8_t *)"copy never",
        CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NEVER
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1",
        CMDC_API_PB_MEDIA_TYPE_POSTER
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1",
        CMDC_API_PB_MEDIA_TYPE_TRAILER
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.2",
        CMDC_API_PB_MEDIA_TYPE_BOX_COVER
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.1", /*Thumbnail*/
        (uint32_t)CMDC_API_PB_MEDIA_TYPE_THUMBNAIL
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.3",  /*barker channel*/
        (uint32_t)CMDC_API_PB_MEDIA_TYPE_BARKER_CHANNEL
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"dummy",
        CMDC_API_PB_MEDIA_TYPE_THUMBNAIL
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"durn:nnds:Metro:metadata:MediaTypeCS:2007:1.3",
        CMDC_API_PB_MEDIA_TYPE_BARKER_CHANNEL
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2",
        CMDC_API_PB_MEDIA_TYPE_HELP_VIDEO
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.3",
        CMDC_API_PB_MEDIA_TYPE_THEATRE
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.4.1",
        CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.1",
        CMDC_API_PB_MEDIA_TYPE_LOGO
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.2",
        CMDC_API_PB_MEDIA_TYPE_LOGO_HIGHLIGHTED
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:9.1",
        CMDC_API_PB_MEDIA_TYPE_ARR
    },

/* 18.03 - rootType is string */
#if 0
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_ROOT_TYPE,
        (uint8_t *)"store",
        CMDC_API_PB_CLASSIFICATION_ROOT_TYPE_STORE
    },

    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_ROOT_TYPE,
        (uint8_t *)"popular",
        CMDC_API_PB_CLASSIFICATION_ROOT_TYPE_POPULAR
    },
#endif
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1",
        CMDC_API_PB_MATERIAL_CLASSIFICATION_TRAILER
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2.4",
        CMDC_API_PB_MATERIAL_CLASSIFICATION_LINKED_PVOD
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2.3",
        CMDC_API_PB_MATERIAL_CLASSIFICATION_ALTERNATE_PVOD
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:metro:metadata:mediaTypeCS:2007:1.2",
        CMDC_API_PB_MATERIAL_CLASSIFICATION_HELP_VIDEO
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:metro:metadata:viasat:pdl3CS:viaplay:marketing",
        CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIAPLAY
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:metro:metadata:viasat:pdl3CS:videostore:marketing",
        CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIASTORE
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2.6",
        CMDC_API_PB_MATERIAL_CLASSIFICATION_RESTART_TV
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_TYPE,
        (uint8_t *)"selectable",
        CMDC_API_PB_MATERIAL_TYPE_SELECTABLE
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_TYPE,
        (uint8_t *)"supporting",
        CMDC_API_PB_MATERIAL_TYPE_SUPPORTING
    },

 /*   {
        CMDC_API_PROPERTY_MATERIAL_I_SOURCE,
        (uint8_t *)"vod",
        CMDC_API_PB_CONTENT_SOURCE_VOD
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_SOURCE,
        (uint8_t *)"ltv",
        CMDC_API_PB_CONTENT_SOURCE_LTV
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_SOURCE,
        (uint8_t *)"widget",
        CMDC_API_PB_CONTENT_SOURCE_WIDGET
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_SOURCE,
        (uint8_t *)"pdl",
        CMDC_API_PB_CONTENT_SOURCE_PDL
    },
    {
        CMDC_API_PROPERTY_MATERIAL_I_SOURCE,
        (uint8_t *)"group",
        CMDC_API_PB_CONTENT_SOURCE_XPUSH
    },
*/
#if 0
    {
        CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_TYPE,
        (uint8_t *)"event",
        CMDC_API_PB_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_EVENT
    },
    {
        CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_TYPE,
        (uint8_t *)"window",
        CMDC_API_PB_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_WINDOW
    },
#endif
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE,
        (uint8_t *)"event",
        CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE,
        (uint8_t *)"window",
        CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"dvb",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"ndsabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"pdl",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"vodrtsp",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"smoothabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"mpegdashabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"udpspts",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"rtpspts",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"pvr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"file",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,
        (uint8_t *)"avOnly",
        CMDC_API_PB_SERVICE_RECORD_CONTROL_AVONLY
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,
        (uint8_t *)"bookingOnly",
        CMDC_API_PB_SERVICE_RECORD_CONTROL_BOOKINGONLY
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,
        (uint8_t *)"all",
        CMDC_API_PB_SERVICE_RECORD_CONTROL_ALL
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,
        (uint8_t *)"noRecording",
        CMDC_API_PB_SERVICE_RECORD_CONTROL_NORECORDING
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL,
        (uint8_t *)"startBoth",
        CMDC_API_PB_SERVICE_REPLAY_CONTROL_STARTBOTH
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL,
        (uint8_t *)"avFirst",
        CMDC_API_PB_SERVICE_REPLAY_CONTROL_AVFIRST
    },
    {
        CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL,
        (uint8_t *)"itvFirst",
        CMDC_API_PB_SERVICE_REPLAY_CONTROL_ITVFIRST
    },
    {
        CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION,
        (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:ACTOR",
        CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ACTOR
    },
    {
        CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION,
        (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:DIRECTOR",
        CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_DIRECTOR
    },
    {
        CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION,
        (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:PRODUCER",
        CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_PRODUCER
    },
/* spec 18.03 deprecated */
#if 0
    {
        CMDC_API_PROPERTY_CONTENT_MEDIA_I_CONTENT_SOURCE,
        (uint8_t *)"vod",
        CMDC_API_PB_CONTENT_SOURCE_VOD
    },
    {
        CMDC_API_PROPERTY_CONTENT_MEDIA_I_CONTENT_SOURCE,
        (uint8_t *)"pdl",
        CMDC_API_PB_CONTENT_SOURCE_PDL
    },
#endif
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"dvb",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_DVB
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"mpaa",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_MPAA
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"ustv",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_USTV
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"ofrb",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_OFRB
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"cstv",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CSTV
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"fctv",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_FCTV
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"rqc",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_RQC
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"custom",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CUSTOM
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"xsi",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_XSI
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"ccnr",
        CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CCNR
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"vod",
        CMDC_API_PB_CONTENT_SOURCE_VOD
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"ltv",
        CMDC_API_PB_CONTENT_SOURCE_LTV
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"widget",
        CMDC_API_PB_CONTENT_SOURCE_WIDGET
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"pdl",
        CMDC_API_PB_CONTENT_SOURCE_PDL
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"xpush",
        CMDC_API_PB_CONTENT_SOURCE_XPUSH
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"pvr",
        CMDC_API_PB_CONTENT_SOURCE_PVR
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"hn",
        CMDC_API_PB_CONTENT_SOURCE_HN
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"group",
        CMDC_API_PB_CONTENT_SOURCE_GROUP
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"widget",
        CMDC_API_PB_CONTENT_SOURCE_WIDGET
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"pdl",
        CMDC_API_PB_CONTENT_SOURCE_PDL
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"xpush",
        CMDC_API_PB_CONTENT_SOURCE_XPUSH
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"pvr",
        CMDC_API_PB_CONTENT_SOURCE_PVR
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"hn",
        CMDC_API_PB_CONTENT_SOURCE_HN
    },
    {
        CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"group",
        CMDC_API_PB_CONTENT_SOURCE_GROUP
    },
    {
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
        (uint8_t *)"sd",
        CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD
    },
    {
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
        (uint8_t *)"hd",
        CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD
    },
    {
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
        (uint8_t *)"3d",
        CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D
    },
    {
        CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE,
        (uint8_t *)"pay",
        CMDC_API_PB_PRICE_FILTER_PAY
    },
    {
        CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE,
        (uint8_t *)"free",
        CMDC_API_PB_PRICE_FILTER_FREE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"dvb",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"ndsabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"pdl",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"vodrtsp",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"hlsabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"smoothabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"mpegdashabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"file",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"browser",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_BROWSER
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,
        (uint8_t *)"mhsi",
        CMDC_API_PB_OOB_TUNNEL_I_USAGE_MHSI
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,
        (uint8_t *)"si",
        CMDC_API_PB_OOB_TUNNEL_I_USAGE_SI
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,
        (uint8_t *)"swdl",
        CMDC_API_PB_OOB_TUNNEL_I_USAGE_SWDL
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE,
        (uint8_t *)"ip",
        CMDC_API_PB_OOB_TUNNEL_I_MODE_IP
    },
    {
        CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE,
        (uint8_t *)"dsg",
        CMDC_API_PB_OOB_TUNNEL_I_MODE_DSG
    },
    {
        CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE,
        (uint8_t *)"ipv4",
        CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV4
    },
    {
        CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE,
        (uint8_t *)"ipv6",
        CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV6
    },
    {
        CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE,
        (uint8_t *)"fqdn",
        CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_FQDN
    },
    {
        CMDC_API_PROPERTY_STATUS_I_CMDC,
        (uint8_t *)"running",
        CMDC_API_PB_STATUS_RUNNING
    },
    {
        CMDC_API_PROPERTY_STATUS_I_CMDC,
        (uint8_t *)"error",
        CMDC_API_PB_STATUS_ERROR
    },
    {
        CMDC_API_PROPERTY_STATUS_I_TWC,
        (uint8_t *)"running",
        CMDC_API_PB_STATUS_RUNNING
    },
    {
        CMDC_API_PROPERTY_STATUS_I_TWC,
        (uint8_t *)"error",
        CMDC_API_PB_STATUS_ERROR
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"ndsabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"hlsabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"smoothabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"mpegdashabr",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"udpspts",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"rtpspts",
        CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
        (uint8_t *)"abr",
        CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
        (uint8_t *)"cable",
        CMDC_API_PB_SERVICE_DELIVERY_TYPE_CABLE
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
        (uint8_t *)"satellite",
        CMDC_API_PB_SERVICE_DELIVERY_TYPE_SATELLITE
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
        (uint8_t *)"multicast",
        CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
        (uint8_t *)"ipv4asm",
        CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4ASM
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
        (uint8_t *)"ipv4ssm",
        CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4SSM
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
        (uint8_t *)"ipv6asm",
        CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6ASM
    },
    {
        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
        (uint8_t *)"ipv6ssm",
        CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6SSM
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"alpha",
        CMDC_API_PB_SORT_TYPE_ALPHA,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"broadcastDateTime",
        CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"relevancy",
        CMDC_API_PB_SORT_TYPE_RELEVANCY,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"seq",
        CMDC_API_PB_SORT_TYPE_SEQ,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"specialChronological",
        CMDC_API_PB_SORT_TYPE_SPECIAL_CHRONOLOGICAL,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"starRating",
        CMDC_API_PB_SORT_TYPE_STAR_RATING,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"seasonNumber",
        CMDC_API_PB_SORT_TYPE_SEASON_NUMBER,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"episodeNumber",
        CMDC_API_PB_SORT_TYPE_EPISODE_NUMBER,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"productionLocation",
        CMDC_API_PB_SORT_TYPE_COUNTRY_OF_ORIGIN
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"yearOfRelease",
        CMDC_API_PB_SORT_TYPE_YEAR_OF_RELEASE,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"title",
        CMDC_API_PB_SORT_TYPE_TITLE,
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"lastRefDateTime",
        CMDC_API_PB_SORT_TYPE_LAST_REFERRED_DATE_TIME
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"logicalChannelNumber",
        CMDC_API_PB_SORT_TYPE_LOGICAL_CHANNEL_NUMBER
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"service",
        CMDC_API_PB_SORT_TYPE_SERVICE_ORDER
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"name",
        CMDC_API_PB_SORT_TYPE_SERVICE_NAME
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"type",
        CMDC_API_PB_SORT_TYPE_SERVICE_TYPE
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"sortTitle",
        CMDC_API_PB_SORT_TYPE_SORT_TITLE
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"provider",
        CMDC_API_PB_SORT_TYPE_PROVIDER
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"exhibitionDateTime",
        CMDC_API_PB_SORT_TYPE_EXHIBITION_DATETIME
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"productionYear",
        CMDC_API_PB_SORT_TYPE_PRODUCTION_YEAR
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"popularity",
        CMDC_API_PB_SORT_TYPE_POPULARITY
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"price",
        CMDC_API_PB_SORT_TYPE_PRICE
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"priority",
        CMDC_API_PB_SORT_TYPE_PRIORITY
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"expiryDateTime",
        CMDC_API_PB_SORT_TYPE_EXPIRY_DATE_TIME
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"purchaseDateTime",
        CMDC_API_PB_SORT_TYPE_PURCHASE_DATE_TIME
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"dateTimeAdded",
        CMDC_API_PB_SORT_TYPE_DATE_TIME_ADDED
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT,
        (uint8_t *)"groupOrder",
        CMDC_API_PB_SORT_TYPE_GROUP_ORDER
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_EMI,
        (uint8_t *)"copy freely",
        CMDC_API_PB_EMI_TYPE_COPY_FREELY
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_EMI,
        (uint8_t *)"copy no more",
        CMDC_API_PB_EMI_TYPE_COPY_NO_MORE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_EMI,
        (uint8_t *)"copy once",
        CMDC_API_PB_EMI_TYPE_COPY_ONCE
    },
    {
        CMDC_API_PROPERTY_CONTENT_I_EMI,
        (uint8_t *)"copy never",
        CMDC_API_PB_EMI_TYPE_COPY_NEVER
    },
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE,
        (uint8_t *)"series",
        CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES
    },
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE,
        (uint8_t *)"show",
        CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW
    },
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE,
        (uint8_t *)"presentation",
        CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION
    }
};


static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_classification_classification_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_CRID_URI,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    },
    {
        SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC
    }
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_classification_parent_classification_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_CRID_URI,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    }
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_material_instance_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_IMI_URI,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    },
    {
        SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC
    }
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_material_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_I_CONTENT_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC
    },
    {
        SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_XSI
    },
    {
        SYSTEMLOCATOR_PROPID_S_CRID_URI,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    }
};

static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_content_parent_group_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    }
};

static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_content_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_CRID_URI,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    },
    {
        SYSTEMLOCATOR_PROPID_I_CONTENT_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC
    },
    {
        SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_XSI
    }
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_content_instance_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_IMI_URI,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    },
    {
        SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC
    }
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_content_media_content_instance_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_IMI_URI,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    }
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_content_channel_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    },
    {
        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    },
    {
        SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    },
    {
        SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    }
};

static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_content_recording_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_RECORDING_ID,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_PPS
    }
};

static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_service_channel_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    },
    {
        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    },
    {
        SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    },
    {
        SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,
        TEST_CMDC_PROPERTY_TYPE_INTEGER,
        SYSTEMLOCATOR_PROTOCOL_DVB
    }
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_product_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    },
};
static const TEST_CMDC_SYSLOC_PROP_TYPE_MAP f_test_cmdc_proposal_id_syslocs[]=
{
    {
        SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
        TEST_CMDC_PROPERTY_TYPE_STRING,
        SYSTEMLOCATOR_PROTOCOL_TVA
    }
};

static const TEST_CMDC_SYSLOC_TYPE_MAP f_test_cmdc_classification_sysloc_type_map[]=
{
    {
        CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_classification_classification_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_classification_classification_id_syslocs
    },
    {
        CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_classification_parent_classification_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_classification_parent_classification_id_syslocs
    }
};
static const TEST_CMDC_SYSLOC_TYPE_MAP f_test_cmdc_material_sysloc_type_map[]=
{
    {
        CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_material_instance_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_material_instance_id_syslocs
    },
    {
        CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_material_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_material_id_syslocs
    }
};
static const TEST_CMDC_SYSLOC_TYPE_MAP f_test_cmdc_content_sysloc_type_map[]=
{
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_parent_group_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_parent_group_id_syslocs
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_id_syslocs
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_instance_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_instance_id_syslocs
    },
    {
        CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_INSTANCE_ID,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_media_content_instance_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_media_content_instance_id_syslocs
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_channel_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_channel_syslocs
    },
    {
        CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_recording_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_recording_id_syslocs
    }
};

static const TEST_CMDC_SYSLOC_TYPE_MAP f_test_cmdc_service_list_sysloc_type_map[]=
{
    {
        CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_service_channel_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_service_channel_syslocs
    }
};

static const TEST_CMDC_SYSLOC_TYPE_MAP f_test_cmdc_channel_facet_sysloc_type_map[]=
{
    {
        CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_channel_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_channel_syslocs
    }
};

static const TEST_CMDC_SYSLOC_TYPE_MAP f_test_cmdc_group_reference_id_sysloc_type_map[]=
{
    {
        CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID,
        (uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_parent_group_id_syslocs),
        (TEST_CMDC_SYSLOC_PROP_TYPE_MAP*)&f_test_cmdc_content_parent_group_id_syslocs
    }
};

static const TEST_CMDC_SYSLOC_MAP f_test_content_sysloc_map[]=
{
   {(uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_content_sysloc_type_map),
    (TEST_CMDC_SYSLOC_TYPE_MAP*)&f_test_cmdc_content_sysloc_type_map}
};
static const TEST_CMDC_SYSLOC_MAP f_test_classification_sysloc_map[]=
{
   {(uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_classification_sysloc_type_map),
    (TEST_CMDC_SYSLOC_TYPE_MAP*)&f_test_cmdc_classification_sysloc_type_map}
};
static const TEST_CMDC_SYSLOC_MAP f_test_material_sysloc_map[]=
{
   {(uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_material_sysloc_type_map),
    (TEST_CMDC_SYSLOC_TYPE_MAP*)&f_test_cmdc_material_sysloc_type_map}
};

static const TEST_CMDC_SYSLOC_MAP f_test_channel_facet_sysloc_map[]=
{
   {(uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_channel_facet_sysloc_type_map),
    (TEST_CMDC_SYSLOC_TYPE_MAP*)&f_test_cmdc_channel_facet_sysloc_type_map}
};

static const TEST_CMDC_SYSLOC_MAP f_test_service_list_sysloc_map[]=
{
   {(uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_service_list_sysloc_type_map),
    (TEST_CMDC_SYSLOC_TYPE_MAP*)&f_test_cmdc_service_list_sysloc_type_map}
};

static const TEST_CMDC_SYSLOC_MAP f_test_groupreference_sysloc_map[]=
{
   {(uint32_t)TEST_NUM_ARRAY_ELEM(f_test_cmdc_group_reference_id_sysloc_type_map),
    (TEST_CMDC_SYSLOC_TYPE_MAP*)&f_test_cmdc_group_reference_id_sysloc_type_map}
};

static const TEST_CMDC_SYSLOC_MAP *f_test_cmdc_sysloc_map_list[TEST_MAX_NUM_SYSLOC_PROPERTIES]=
{
    (TEST_CMDC_SYSLOC_MAP*)&f_test_content_sysloc_map,
    (TEST_CMDC_SYSLOC_MAP*)&f_test_classification_sysloc_map,
    (TEST_CMDC_SYSLOC_MAP*)&f_test_material_sysloc_map,
    (TEST_CMDC_SYSLOC_MAP*)&f_test_channel_facet_sysloc_map,
    (TEST_CMDC_SYSLOC_MAP*)&f_test_service_list_sysloc_map,
    (TEST_CMDC_SYSLOC_MAP*)&f_test_groupreference_sysloc_map
};

/**********************************************************************************
                                FUNCTIONS
**********************************************************************************/

/* This file also needs to have functions for getting object or property mappings as in test_cmdc_bb_mappings.h.
 */
SYSTEM_STATUS test_cmdc_map_GetObjectMap(uint32_t	object_type,
                        	TEST_CMDC_OBJECT_MAP   **object_map)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t i;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_map_GetObjectMap\n"));

    for(i = 0;i < TEST_MAX_NUM_OBJECTS;i++)
    {
        if(object_type == f_test_cmdc_object_list[i]->object_type)
        {
            CMDC_TEST_ERROR(("i = %d, object_type = %d", i, object_type));
            (*object_map) = (TEST_CMDC_OBJECT_MAP *)f_test_cmdc_object_list[i];
            status = TEST_CMDC_STATUS_OK;
            break;
        }
    }
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB_MAP : Object map not found"));
    }
    else
    {
        /*MISRA*/
    }
    CMDC_TEST_FUNC_EXIT (status);
    return status;
}

SYSTEM_STATUS test_cmdc_map_GetPropertyMap(uint32_t    object_type,
                             uint32_t                prop_id,
                             TEST_CMDC_PROPERTY_MAP **prop_map)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t i,j;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_map_GetPropertyMap\n"));

    for(i = 0;i < TEST_MAX_NUM_OBJECTS;i++)
    {
       if(object_type == f_test_cmdc_object_list[i]->object_type)
       {
           for(j = 0;j < f_test_cmdc_object_list[i]->num_props;j++)
           {
               if(prop_id == f_test_cmdc_object_list[i]->prop[j].id)
               {
                   *prop_map = &f_test_cmdc_object_list[i]->prop[j];
                   status = TEST_CMDC_STATUS_OK;
                   break;
               }
           }
           break;
       }
    }

    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB_MAP : Property map not found"));
    }
    else
    {
        /*MISRA*/
    }

    CMDC_TEST_FUNC_EXIT (status);
    return status;
}

SYSTEM_STATUS test_cmdc_map_GetSubObjectType(uint32_t	parent_object_type,
                            uint32_t  child_object_type,
                        	uint32_t  **act_child_object_type)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t i;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_map_GetSubObjectMap\n"));

    for(i = 0;i < TEST_MAX_NUM_SUB_OBJECTS;i++)
    {
        if(parent_object_type == f_test_cmdc_sub_objects[i].parent_obj_type)
        {
            if(child_object_type == f_test_cmdc_sub_objects[i].child_obj_type)
            {
                *act_child_object_type = (uint32_t *)f_test_cmdc_sub_objects[i].act_child_obj_type;
                status = TEST_CMDC_STATUS_OK;
                break;
            }
        }
    }

    CMDC_TEST_FUNC_EXIT (status);
    return status;
}

SYSTEM_STATUS test_cmdc_map_GetStringEnumMap(uint32_t	property_id,
                                                 	uint8_t *xml_string,uint32_t *enum_value)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t i;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_map_GetStringEnumMap\n"));

    do
    {
        for(i = 0;i < TEST_MAX_NUM_STRING_ENUM_MAP;i++)
        {
            if(property_id == f_test_cmdc_string_enum_map[i].property_id)
            {
                CMDC_TEST_DEBUG(("TEST_CMDC_BB_MAP : STRING TO ENUM String : %s, xml_string = %s",f_test_cmdc_string_enum_map[i].xml_string, xml_string));
                if(0 == strcasecmp((char *)xml_string,(char *)f_test_cmdc_string_enum_map[i].xml_string))
                {
                    *enum_value = f_test_cmdc_string_enum_map[i].property_in_integer;
                    CMDC_TEST_DEBUG(("TEST_CMDC_BB_MAP : STRING TO ENUM Integer : %d\n",f_test_cmdc_string_enum_map[i].property_in_integer));
                    status = TEST_CMDC_STATUS_OK;
                    break;
                }
            }
        }
    }while(0);

    CMDC_TEST_FUNC_EXIT (status);
    return status;
}
SYSTEM_STATUS test_cmdc_map_GetSyslocMap(uint32_t	sysloc_property_id,
                        	TEST_CMDC_SYSLOC_TYPE_MAP   **sysloc_map)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t i,j;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_map_GetSyslocMap\n"));

    for(i = 0;i < TEST_MAX_NUM_SYSLOC_PROPERTIES;i++)
    {
        for(j = 0;j < f_test_cmdc_sysloc_map_list[i]->num_sysloc_maps;j++)
        {
            if(sysloc_property_id == f_test_cmdc_sysloc_map_list[i]->sysloc_map[j].sysloc_property_id)
            {
                    (*sysloc_map) = &f_test_cmdc_sysloc_map_list[i]->sysloc_map[j];
                    status = TEST_CMDC_STATUS_OK;
                    break;
            }
        }
    }
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB_MAP : Sysloc map not found"));
    }
    else
    {
        /*MISRA*/
    }

    CMDC_TEST_FUNC_EXIT (status);
    return status;
}



