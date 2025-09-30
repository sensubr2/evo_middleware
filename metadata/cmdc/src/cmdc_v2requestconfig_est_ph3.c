#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_stringtoval.h"
#include "cmdc_v2requestconfig.h"

static CMDC_Urlg_Request_Config_t requestConfigArray[] =
{
        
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
    }
};

CMDC_Urlg_Request_Config_t *CMDC_Get_requestConfigArray(void)
{
    return requestConfigArray;
}

uint32_t CMDC_Get_requestConfigArraySize(void)
{
    return sizeof(requestConfigArray) / sizeof(requestConfigArray[0]);
}



