#include <systemutil_hash.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_property.h"
#include "cmdc_private_property.h"
#include "cmdc_idm_superset.h"

char *gCmdcIdmPsetStr[] =
{
    (char *)CMDC_IDM_PSET_STR_BEGIN,
    (char *)CMDC_IDM_PSET_STR_CONTENT_PS0,
    (char *)CMDC_IDM_PSET_STR_CONTENT_PS1,
    (char *)CMDC_IDM_PSET_STR_CONTENT_PS2,
    (char *)CMDC_IDM_PSET_STR_CONTENT_PS3,
    (char *)CMDC_IDM_PSET_STR_END
};

char *gCmdcIdmPsetSrvStr[] =
{
    (char *)CMDC_IDM_PSET_SRV_STR_BEGIN,
    (char *)CMDC_IDM_PSET_SRV_STR_SERVICE_GRP_1,
    (char *)CMDC_IDM_PSET_SRV_STR_END
};


static CMDC_IDMAN_ObjProperty_t gOfferPropList[] =
{
    {
        CMDC_API_PROPERTY_OFFER_I_ID,
        "id",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES,
        (char *)"offerNdsDrmAttributes",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME,
        "startDateTime",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_SYSTEMTIME,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME,
        "expiryDateTime",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_SYSTEMTIME,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS,
        "plannerRetention",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_S_DESCRIPTION,
        "description",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD,
        (char *)"offerPayload",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,   /* Change Later, TBD */
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_I_OFFER_PAYLOAD_SIZE,
        "offerPayloadSize",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_S_LOCATOR,
        (char *)"locator",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_S_NAME,
        (char *)"name",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA,
        (char *)"media",
        {0U},
        CMDC_IDM_PROP_TYPE_ARRAY,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_API_PROPERTY_MEDIA_OBJECT,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_I_PRIORITY,
        "priority",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS,
        "purchaseOptions",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME,
        "lastBuyDateTime",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_SYSTEMTIME,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }

};

static CMDC_IDMAN_ObjProperty_t gOfferNdsDrmAttributesPropList[] =
{

    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV,
        "isIppv",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV,
        "isOppv",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION,
        "isSubscription",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU,
        "isIsu",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
        "isDrmFree",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM,
        "hasFecm",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE,
        "price",
        {0U},
        CMDC_IDM_PROP_TYPE_DOUBLE_INT,
        CMDC_PARAM_DATATYPE_INT64,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL,
        "currencySymbol",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE,
        "isBundle",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION,
        "rentalDuration",
        {0U},
        CMDC_IDM_PROP_TYPE_DOUBLE_INT,
        CMDC_PARAM_DATATYPE_SYSTEMTIME,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gMediaPropList[] =
{
    {
        CMDC_API_PROPERTY_MEDIA_S_URI,
        "uri",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        "classification",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE,
        (char *)"mimeType",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_MEDIA_OBJECT_EXTENDED_PARENTAL_RATING,
        (char *)"parentalRating",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_MEDIA_B_ADULT,
        (char *)"adult",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_HEIGHT,
        "height",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_MEDIA_I_WIDTH,
        "width",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gExtendedParentalRatingPropList[] =
{
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        "scheme",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING,
        "rating",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES,
        "advisories",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gPurchaseOptions[]=
{
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_OFFER_ID,
        "offerId",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_B_IS_AUTHORIZED,
        "isAuthorized",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION,
        "purchaseOption",
        {0U},
        CMDC_IDM_PROP_TYPE_ARRAY,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE,
        "offerCookie",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gPurchaseOption[] =
{
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID,
        "uid",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION,
        "description",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
        "messageRef",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_OFFERID,
        "offerId",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
        "listedPrice",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_CURRENCY,
        "currency",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_BUNDLE_RESELECT,
        "bundleReselect",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,/*NEED TO ASK WEHTHER TO ADD NEW PROPERTY OBJECT HERE*/
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_SWAP_OFFER,
        "swapOffer",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,/*NEED TO ASK WEHTHER TO ADD NEW PROPERTY OBJECT HERE*/
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_NEW_BUNDLE,
        "newBundle",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,/*NEED TO ASK WEHTHER TO ADD NEW PROPERTY OBJECT HERE*/
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_MONETARY,
        "monetary",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_HEP_API_PROPERTY_MONETARY_OBJECT,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_PROMOTION,
        "promotion",
        {0U},
        CMDC_IDM_PROP_TYPE_OBJECT,
        CMDC_PARAM_DATATYPE_OBJECT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_HEP_API_PROPERTY_PROMOTION_OBJECT,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gMonetary[] =
{
    {
        CMDC_HEP_API_PROPERTY_MONETARY_S_TYPE,
        "type",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION,
        "expiration",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_SYSTEMTIME,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_MONETARY_I_PROMOTION,
        "promotion",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gPromotion[] =
{
    {
        CMDC_HEP_API_PROPERTY_PROMOTION_S_NAME,
        "name",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PROMOTION_I64_DISCOUNT_AMOUNT,
        "discountAmount",
        {0U},
        CMDC_IDM_PROP_TYPE_DOUBLE_INT,
        CMDC_PARAM_DATATYPE_INT64,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PROMOTION_I_DISCOUNT_PERCENTAGE,
        "discountPercentage",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PROMOTION_I64_FINAL_PRICE,
        "finalPrice",
        {0U},
        CMDC_IDM_PROP_TYPE_DOUBLE_INT,
        CMDC_PARAM_DATATYPE_INT64,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_HEP_API_PROPERTY_PROMOTION_SYSTIME_RENTAL_PERIOD,
        "rentalPeriod",
        {0U},
        CMDC_IDM_PROP_TYPE_DOUBLE_INT,
        CMDC_PARAM_DATATYPE_SYSTEMTIME,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gContentInstanceDeliveryPropList[] =
{

    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID,
        "instanceId",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMLOCATOR,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI,
        "uri",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        "deliveryType",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID,
        "physicalContentId",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL,
        "keyfileUrl",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE,
        "fileSize",
        {0U},
        CMDC_IDM_PROP_TYPE_DOUBLE_INT,
        CMDC_PARAM_DATATYPE_INT64,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN,
        "drmToken",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE,
        "drmFree",
        {0U},
        CMDC_IDM_PROP_TYPE_BOOLEAN,
        CMDC_PARAM_DATATYPE_BOOL,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }

};


static CMDC_IDMAN_ObjProperty_t gCatalogueIdPropList[] =
{
    {
        CMDC_API_PROPERTY_CATALOGUE_S_ID,
        "id",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,
        {0U},
        {0U},
        {0U}
    }
};

static CMDC_IDMAN_ObjProperty_t gErrorPropList[] =
{
    {
        CMDC_API_PROPERTY_ERROR_S_DESCRIPTIONS,
        "descriptions",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,   /* Actual Object ID of this property */
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_ERROR_S_ID,
        "id",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,   /* Actual Object ID of this property */
        {0U},
        {0U},
        {0U}
    },
    {
        CMDC_API_PROPERTY_ERROR_S_SOURCE,
        "source",
        {0U},
        CMDC_IDM_PROP_TYPE_STRING,
        CMDC_PARAM_DATATYPE_SYSTEMSTRING,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,   /* Actual Object ID of this property */
        {0U},
        {0U},
        {0U}
    }
};


static CMDC_IDMAN_ObjProperty_t gHeaderPropList[] =
{
    {
        CMDC_API_PROPERTY_HEADER_I_TOTAL,
        "total",
        {0U},
        CMDC_IDM_PROP_TYPE_INT,
        CMDC_PARAM_DATATYPE_INT,
        CMDC_IDM_PSET_NOT_SUPPORTED,
        CMDC_IDM_INVALID_PROP_ID,   /* Actual Object ID of this property */
        {0U},
        {0U},
        {0U}
    }
};


CMDC_IDMAN_SchemaObj_t gCmdcIdmSchemaObjList[] =
{
    /*              Obj Id                                             Obj Name                PC      Num Prp        Prop List                       */
    {CMDC_API_PROPERTY_OFFER_OBJECT                             , "offers"                  , {0U}   , (sizeof(gOfferPropList)/sizeof(gOfferPropList[0]))                                               , gOfferPropList                      },
    {CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT          , "offerNdsDrmAttributes"   , {0U}   , (sizeof(gOfferNdsDrmAttributesPropList)/sizeof(gOfferNdsDrmAttributesPropList[0]))               , gOfferNdsDrmAttributesPropList      },
    {CMDC_API_PROPERTY_MEDIA_OBJECT                             , "media"                   , {0U}   , (sizeof(gMediaPropList)/sizeof(gMediaPropList[0]))                                               , gMediaPropList                      },
    {CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT          , "parentalRating"          , {0U}   , (sizeof(gExtendedParentalRatingPropList)/sizeof(gExtendedParentalRatingPropList[0]))             , gExtendedParentalRatingPropList     },
    {CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT              , "purchaseOptions"         , {0U}   , (sizeof(gPurchaseOptions)/sizeof(gPurchaseOptions[0]))                                           , gPurchaseOptions                    },
    {CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT               , "PurchaseOpt"             , {0U}   , (sizeof(gPurchaseOption)/sizeof(gPurchaseOption[0]))                                             , gPurchaseOption                     },
    {CMDC_HEP_API_PROPERTY_MONETARY_OBJECT                      , "Monetary"                , {0U}   , (sizeof(gMonetary)/sizeof(gMonetary[0]))                                                         , gMonetary                           },
    {CMDC_HEP_API_PROPERTY_PROMOTION_OBJECT                     , "promotion"               , {0U}   , (sizeof(gPromotion)/sizeof(gPromotion[0]))                                                       , gPromotion                          },
    {CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT         , "deliveries"              , {0U}   , (sizeof(gContentInstanceDeliveryPropList)/sizeof(gContentInstanceDeliveryPropList[0]))           , gContentInstanceDeliveryPropList    },
    {CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT                      , "catalogueId"             , {0U}   , (sizeof(gCatalogueIdPropList)/sizeof(gCatalogueIdPropList[0]))                                   , gCatalogueIdPropList                },
    {CMDC_API_PROPERTY_HEADER_OBJECT                            , "header"                  , {0U}   , (sizeof(gHeaderPropList)/sizeof(gHeaderPropList[0]))                                             , gHeaderPropList                     },
    {CMDC_API_PROPERTY_ERROR_OBJECT                             , "error"                   , {0U}   , (sizeof(gErrorPropList)/sizeof(gErrorPropList[0]))                                               , gErrorPropList                      }
    
 };

CMDC_IDMAN_ResponseSchema_t gCmdcIdmStaticSchema =
{
    0U, (sizeof(gCmdcIdmSchemaObjList)/sizeof(gCmdcIdmSchemaObjList[0])), gCmdcIdmSchemaObjList, NULL
};


char **CMDC_Idm_Get_PsetStr(void)
{
    return gCmdcIdmPsetStr;
}

char **CMDC_Idm_Get_PsetSrvStr(void)
{
    return gCmdcIdmPsetSrvStr;
}

CMDC_IDMAN_ResponseSchema_t CMDC_Idm_Get_StaticSchema(void)
{
    return gCmdcIdmStaticSchema;
}

