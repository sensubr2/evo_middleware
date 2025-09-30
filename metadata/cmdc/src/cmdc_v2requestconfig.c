#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_stringtoval.h"
#include "cmdc_v2requestconfig.h"

static CMDC_Urlg_Request_Config_t requestConfigArray[(int32_t)CMDC_API_RETRIEVAL_TYPE_LAST + 1] =
{
    {CMDC_API_RETRIEVAL_TYPE_UNDEF},

    {
        CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
        (uint8_t *)"/cmdc",
        (uint8_t *)"?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_CLASSIFICATION_KEY,
                (uint8_t *)"/classification/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/classification?",
        0U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID,
                (uint8_t *)"/classification/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH,
        (uint8_t *)"/cmdc/classification/search",
        (uint8_t *)"?",
        0U,
        2U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CHANNEL,
                (uint8_t *)"/channel~",
                CMDC_FILTER_PARAM_TYPE_CHANNEL,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_SERVICE_LIST,
                (uint8_t *)"/serviceId~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,
        (uint8_t *)"/cmdc",
        (uint8_t *)"?",
        2U,
        2U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                1U
             },

             {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/uri?",
        3U,
        3U,
        {
            {

                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                1U
             },

             {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            },
            {
                (uint32_t)CMDC_API_FILTER_I_OFFER_ID,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_UINT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                3U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID,
                (uint8_t *)"/group/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/next/content?",
        2U,
        3U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_PROFILE_ID,
                (uint8_t *)"/client/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID,
                (uint8_t *)"/group/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_MEMBER_NUM,
                (uint8_t *)"/memberNumber/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                3U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content?",
        0U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH},

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
        (uint8_t *)"/cmdc/search/",
        (uint8_t *)"/content/suggest?",
        1U,
        2U,
        {
            {
                (uint32_t)CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,
                (uint8_t *)"",
                CMDC_FILTER_PARAM_TYPE_BITFIELD,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_S_SEARCH_STRING,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_S_SEARCH_STRING,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,
                2U
            }
        }
    },

    {CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK},
    {CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST},
    {CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES},

    {
        CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content/preference/recommend?",
        3U,
        4U,
        {
            {
                (uint32_t)CMDC_API_FILTER_I_PANEL,
                (uint8_t *)"/recommend/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CHANNEL,
                (uint8_t *)"/channel/",
                CMDC_FILTER_PARAM_TYPE_CHANNEL,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                (uint8_t *)"/window/",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                3U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                4U
            },
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content/context/recommend?",
        4U,
        4U,
        {
            {
                (uint32_t)CMDC_API_FILTER_I_PANEL,
                (uint8_t *)"/recommend/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_S_GENRE,
                (uint8_t *)"/genre/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                (uint8_t *)"/window/",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                3U

            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                4U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING,
        (uint8_t *)"/cmdc",
        (uint8_t *)"?",
        5U,
        5U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_PROFILE_ID,
                (uint8_t *)"/client/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_PANEL,
                (uint8_t *)"/recommend/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_SOURCE,
                (uint8_t *)"/source/",
                CMDC_FILTER_PARAM_TYPE_ENUM,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                3U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                4U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_CONTENT_RATING,
                (uint8_t *)"/rating/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                5U
            }
        }
    },

    {CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON},

    {CMDC_API_RETRIEVAL_TYPE_BUNDLE_PROPOSAL},

    {CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE},

    {CMDC_API_RETRIEVAL_TYPE_CLICK_MESSAGE},

    {CMDC_API_RETRIEVAL_TYPE_PROMOTION_MESSAGE},

    {CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL},

    {CMDC_API_RETRIEVAL_TYPE_CHANNEL_PRODUCT_LIST},

    {CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST},

    {CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT},

    {CMDC_API_RETRIEVAL_TYPE_PURCHASED_PRODUCT_LIST},

    {CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT},

    {
        CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/services?",
        0U,
        0U
    },

    {
        CMDC_API_RETRIEVAL_TYPE_GRID_LIST,
        (uint8_t *)"/cmdc/services",
        (uint8_t *)"?",
        2U,
        2U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                (uint8_t *)"/schedule/",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                1U

            },
            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                2U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO,
        (uint8_t *)"/cmdc/utility",
        (uint8_t *)"",
        0U,
        2U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_COUNTRY,
                (uint8_t *)"/timeOffset/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_I_TIME_REGION,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_TIME_REGION,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_S_COUNTRY,
                2U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/contentmedia?",
        0U,
        0U,
            {
            {0U}
        }
    },

   {
        CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_I_OFFER_ID,
                (uint8_t *)"/offer/",
                CMDC_FILTER_PARAM_TYPE_UINT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT},

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/offers?",
        1U,
        2U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES,
        (uint8_t *)"/cmdc",
        (uint8_t *)"?",
        2U,
        3U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_OFFER_ID,
                (uint8_t *)"/offer/",
                CMDC_FILTER_PARAM_TYPE_UINT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                3U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CATALOGUE,
        (uint8_t *)"/cmdc/",
        (uint8_t *)"/catalogueId",
        0U,
        3U,/*Evolution : For caltalogue api region Id can be set as filter param*/
        {
            {
                (uint32_t)CMDC_API_FILTER_S_REGION_ID,
                (uint8_t *)"region/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },
            {
                (uint32_t)CMDC_API_FILTER_S_LOCATION_ID,
                (uint8_t *)"location/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },
            {
                (uint32_t)CMDC_API_FILTER_S_DEVICE_TYPE,
                (uint8_t *)"/device/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                2U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_PROVIDER_GROUP_LIST,
        (uint8_t *)"/cmdc/providerGroup",
        (uint8_t *)"?",
        0U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_PROVIDER_GROUP_ID,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_SERVER_STATUS,
        (uint8_t *)"/cmdc/utility/status",
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_MARKETING_TARGET,
        (uint8_t *)"/cmdc/location",
        (uint8_t *)"/marketingTarget",
        0U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_LOCATION_ID,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

#if 0
    {
        CMDC_API_RETRIEVAL_TYPE_OOB_CONFIG,
        (uint8_t *)"/cmdc/utility/oobConfig",
        (uint8_t *)"",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_LOCATION_ID,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },
#endif
    {
        CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL,
        (uint8_t *)"/cmdc/utility/oobConfig/",
        (uint8_t *)"",
        0U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_LOCATION_ID,
                (uint8_t *)"",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_SERVICE_OFFER_LIST,
        (uint8_t *)"/cmdc/service",
        (uint8_t *)"/offers?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_SERVICE_LIST,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_ENTITLED_CONTENT_LIST,
        (uint8_t *)"/cmdc/client",
        (uint8_t *)"/content/entitled?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_CLIENT_ID,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_REGION_INFORMATION,
        (uint8_t *)"/cmdc/region",
        (uint8_t *)"",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_REGION_ID,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }
    },


    {
        CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content/preference/recommend?",
        4U,
        4U,
        {
            {
                (uint32_t)CMDC_API_FILTER_I_PANEL,
                (uint8_t *)"/recommend/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,
                (uint8_t *)"/classification/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                (uint8_t *)"/window/",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                3U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                4U
            },
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content/context/recommend?",
        4U,
        7U,
        {
            {
                (uint32_t)CMDC_API_FILTER_I_PANEL,
                (uint8_t *)"/recommend/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,
                (uint8_t *)"/classification/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                2U
            },


            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CHANNEL,
                (uint8_t *)"/channelAndContent/",
                CMDC_FILTER_PARAM_TYPE_CHANNEL,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_SOURCE,
                (uint8_t *)"/sourceAndContent/",
                CMDC_FILTER_PARAM_TYPE_ENUM,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_I_SOURCE,
                3U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                (uint8_t *)"/window/",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                4U

            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                5U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/content/related/recommend?",
        4U,
        6U,
        {
            {
                (uint32_t)CMDC_API_FILTER_I_PANEL,
                (uint8_t *)"/recommend/",
                CMDC_FILTER_PARAM_TYPE_INT,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CHANNEL,
                (uint8_t *)"/channelAndContent/",
                CMDC_FILTER_PARAM_TYPE_CHANNEL,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_I_SOURCE,
                (uint8_t *)"/sourceAndContent/",
                CMDC_FILTER_PARAM_TYPE_ENUM,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_I_SOURCE,
                3U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                (uint8_t *)"/window/",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                4U

            },

            {
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSTIME,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                5U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION,
        (uint8_t *)"/cmdc",
        (uint8_t *)"?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_SEARCH_STRING,
                (uint8_t *)"/suggest/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                1U
            }
        }

    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_CHAPTERS,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/tracks/chapters?",
        2U,
        2U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                2U
            }

        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/rate?",
        3U,
        3U,
        {
            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
                (uint8_t *)"/content/",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                0U,
                1U
            },

            {
                (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
                (uint8_t *)"~",
                CMDC_FILTER_PARAM_TYPE_SYSLOC,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
                0U,
                2U
            },

            {
                (uint32_t)CMDC_API_FILTER_S_CLIENT_ID,
                (uint8_t *)"/client/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
                0U,
                3U
            }

        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION,
        (uint8_t *)"/cmdc",
        (uint8_t *)"/labelledSuggestion?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_SEARCH_STRING,
                (uint8_t *)"/suggest/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                0U,
                1U
            }
        }
    },

    {
        CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP,
        (uint8_t *)"/cmdc/utility/classificationIdLookUp",
        (uint8_t *)"?",
        1U,
        1U,
        {
            {
                (uint32_t)CMDC_API_FILTER_S_CLASSIFICATION_KEY,
                (uint8_t *)"/",
                CMDC_FILTER_PARAM_TYPE_SYSSTR,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
                0U,
                1U
            }
        }
    },

    {CMDC_API_RETRIEVAL_TYPE_LAST}

};

CMDC_Urlg_Request_Config_t *CMDC_Get_requestConfigArray(void)
{
    return requestConfigArray;
}


