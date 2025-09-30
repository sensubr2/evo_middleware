#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_urlgeneratorconfig.h"
#include "cmdc_hep_requestconfig.h"

static CMDC_HEP_Urlg_Request_Config_t requestConfigArray[(int32_t)CMDC_HEP_API_RETRIEVAL_TYPE_LAST + 1] =
{
    {
        CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF,
        (uint8_t *)"", 
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {
        CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION,
        (uint8_t *)"/hep/purchaseTransaction", 
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {
        CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT,
        (uint8_t *)"/hep/setViewedEvent",
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {
        CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS,
        (uint8_t *)"/hep/resolvePurchaseOptions", 
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {
        CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION,
        (uint8_t *)"/hep/checkAuthorization",
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {
        CMDC_HEP_API_RETRIEVAL_TYPE_COMMIT_PURCHASE,
        (uint8_t *)"/hep/commitPurchase",
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {
        CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY,
        (uint8_t *)"/hep/purchaseHistory",
        (uint8_t *)"",
        0U,
        0U,
        {
            {0U}
        }
    },

    {CMDC_HEP_API_RETRIEVAL_TYPE_LAST}
};

CMDC_HEP_Urlg_Request_Config_t *CMDC_HEP_Get_requestConfigArray(void)
{
    return requestConfigArray;
}


