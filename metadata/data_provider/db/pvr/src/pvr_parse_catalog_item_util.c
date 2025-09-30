/*****************************************************************************
*  Copyright (c) 2014  : CVTIPL Limited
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
*  File Name         : pvr_parse_catalogitem_util.c
*  Author            : Raviteja K
*  Originated        : 27/03/2015
*
*  Description       : This file contains implimentation to parse PPSC booking catalog item response
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <nds/xstd.h>
/* General Includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "netutils.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "ppsc_api.h"
#include "apirtc.h"

#include "pvr_internal.h"

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
#include "json_parse_catalogitem.h"
#include "pvr_parse_catalog_item_util.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define JPU_LOG(_X_)

static SYSTEM_STATUS JSON_PARSE_FillContentObject(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value);

static SYSTEM_STATUS JSON_PARSE_FillDRMObject(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value);

static SYSTEM_STATUS JSON_PARSE_FillParentalRatingDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value);

static SYSTEM_STATUS JSON_PARSE_FillServiceDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value);

static SYSTEM_STATUS JSON_PARSE_FillViewed(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value);
static SYSTEM_STATUS JSON_PARSE_FillMediaListDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value);

static void FillCatalogItemStringProperty(
                            JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                            uint8_t                    *key,
                            void                       **value,
                            bool                       *skip_value);

static void FillCatalogItemNumberProperty(
                            JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                            uint8_t                    *key,
                            void                       **value,
                            bool                       *skip_value);

static void FillCatalogItemBooleanProperty(
                                JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                                uint8_t                    *key,
                                void                       **value,
                                bool                       *skip_value);

static SYSTEM_STATUS FillCatalogItemObjectInfo(
                                    uint8_t                    *json,
                                    uint32_t                   json_length,
                                    uint32_t                   *ui_index,
                                    JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value);

static SYSTEM_STATUS FillCatalogItemArrayInfo(
                                    uint8_t                    *json,
                                    uint32_t                   json_length,
                                    uint32_t                   *ui_index,
                                    JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value);

static void FillContentObjectStringProperty(
                                    JSON_CONTENT_DETAILS       *content_detail,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value);

static void FillContentObjectNumberProperty(
                                    JSON_CONTENT_DETAILS       *content_detail,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value);

static void FillContentObjectBooleanProperty(
                                JSON_CONTENT_DETAILS       *content_detail,
                                uint8_t                    *key,
                                void                       **value,
                                bool                       *skip_value);

static SYSTEM_STATUS FillContentObjectArrayInfo(
                                    uint8_t                    *json,
                                    uint32_t                   json_length,
                                    uint32_t                   *ui_index,
                                    JSON_CONTENT_DETAILS       *content_detail,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value);

static SYSTEM_STATUS FillContentObjectInfo(
                                    uint8_t                    *json,
                                    uint32_t                   json_length,
                                    uint32_t                   *ui_index,
                                    JSON_CONTENT_DETAILS       *content_detail,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value);

static void FillDRMObjectBooleanProperty(
                                    JSON_DRM_DETAILS            *drm_detail,
                                    uint8_t                     *key,
                                    void                        **value,
                                    bool                        *skip_value);

static void FillDRMObjectNumberProperty(
                                    JSON_DRM_DETAILS            *drm_detail,
                                    uint8_t                     *key,
                                    void                        **value,
                                    bool                        *skip_value);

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
                            bool *              skip_value)
{
    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
    JSON_CATALOG_ITEM_DETAILS       *catalog_item = (((JSON_CATALOG_ITEM_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if (JVT_STRING == value_type)
    {
        FillCatalogItemStringProperty(catalog_item, key, value, skip_value);
    }
    else if (JVT_NUMBER == value_type)
    {
        FillCatalogItemNumberProperty(catalog_item, key, value, skip_value);
    }
    else if (JVT_BOOLEAN == value_type)
    {
        FillCatalogItemBooleanProperty(catalog_item, key, value, skip_value);
    }
    else if (JVT_OBJECT == value_type)
    {
        status = FillCatalogItemObjectInfo(json, json_length, ui_index, catalog_item, key, value, skip_value);
    }
    else if (JVT_ARRAY == value_type)
    {
        status = FillCatalogItemArrayInfo(json, json_length, ui_index, catalog_item, key, value, skip_value);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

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
                        DVB_EVENT_REF                          *p_event_ref)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    JSON_CONTENT_DETAILS    *content = &(catalogItem->content);
    uint8_t                 *channel_str = NULL;
    uint32_t                str_len = 0U;

    if (NULL == content)
    {
        status = SYSTEM_STATUS_INVALID_PARAMETER;
    }
    /* DVB Event reference */
    else  if ((JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(content->event_id))) &&
        (content->channel_details.length > JSON_CTLGITEM_INVALID_STRING_LENGTH))
    {
        channel_str = PVRMalloc(content->channel_details.length+1);

        if (NULL != channel_str)
        {
            str_len = content->channel_details.length+1;
            MEMSET_TO_ZERO(channel_str, content->channel_details.length+1);

            status = JSON_PARSER_UTIL_API_CopyEscapedString(json,
                                                            &(content->channel_details),
                                                            channel_str,
                                                            &str_len);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                if (JSON_CTLGITEM_MAX_CHANNEL_SCAN_PROPERTIES !=
                    sscanf((char *)channel_str, "dvb://%hx.%hx.%hx",
                           &p_event_ref->original_network_id,
                           &p_event_ref->transport_stream_id,
                           &p_event_ref->service_id))
                {
                    JPU_LOG(("Failed to get Content channel details"));
                }
                else
                {
                    p_event_ref->event_id = (USHORT)xint64_t_low(&(content->event_id));
                    status = SYSTEM_STATUS_OK;
                }
            }
            PVRFree(channel_str);
            channel_str = NULL;
        }
    }
    else
    {
        JPU_LOG(("Content element is not rpesent in JSON"));
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSE_FillServiceDetails
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response, parse service object.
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
static SYSTEM_STATUS JSON_PARSE_FillServiceDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    JSON_SERVICE_DETAILS    *service_details = (((JSON_SERVICE_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if ((JVT_STRING == value_type) &&
        (STRING_COMPARE(key, "name") == 0))
    {
        *value = &(service_details->name);
    }
    else if ((JVT_NUMBER == value_type) &&
             (STRING_COMPARE(key, "logicalChannelNumber") == 0))
    {
        *value = &(service_details->logical_channel_number);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSE_FillViewed
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response, parse viewed object.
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
static SYSTEM_STATUS JSON_PARSE_FillViewed(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    JSON_VIEWED_DETAILS     *viewed = (((JSON_VIEWED_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if ((JVT_STRING == value_type) &&
        (STRING_COMPARE(key, "lastPlay") == 0))
    {
        *value = &(viewed->last_played);
    }
    else if ((JVT_NUMBER == value_type) &&
             (STRING_COMPARE(key, "lastPosition") == 0))
    {
        *value = &(viewed->last_position);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSE_FillContentObject
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response update content object in catalog item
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
static SYSTEM_STATUS JSON_PARSE_FillContentObject(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value)
{
    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;
    JSON_CONTENT_DETAILS            *content_detail = (((JSON_CONTENT_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if (JVT_STRING == value_type)
    {
        FillContentObjectStringProperty(content_detail, key, value, skip_value);
    }
    else if (JVT_NUMBER == value_type)
    {
        FillContentObjectNumberProperty(content_detail, key, value, skip_value);
    }
    else if (JVT_BOOLEAN == value_type)
    {
        FillContentObjectBooleanProperty(content_detail, key, value, skip_value);
    }
    else if (JVT_ARRAY == value_type)
    {
        status = FillContentObjectArrayInfo(json, json_length,
                                            ui_index, content_detail,
                                            key, value, skip_value);
    }
    else if (JVT_OBJECT == value_type)
    {
        status = FillContentObjectInfo(json, json_length, ui_index, content_detail, key, value, skip_value);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_PARSE_FillDRMObject
******************************************************************************/
/*!
*  \brief         This function will parse PPS catalog item response
*                 update drm object in catalog item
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
static SYSTEM_STATUS JSON_PARSE_FillDRMObject(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    JSON_DRM_DETAILS *drm_detail = (((JSON_DRM_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    if ((JVT_STRING == value_type) &&
        (STRING_COMPARE(key, "currencySymbol") == 0))
    {
        *value = &(drm_detail->currency_symbol);
    }
    else if (JVT_NUMBER == value_type)
    {
        FillDRMObjectNumberProperty(drm_detail, key, value, skip_value);
    }
    else if (JVT_BOOLEAN == value_type)
    {
        FillDRMObjectBooleanProperty(drm_detail, key, value, skip_value);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*  Function Name : FillDRMObjectNumberProperty
******************************************************************************/
/*!
*  \brief         This function will fill content object number property based
*                 on key comparison.
*
*  \param         [in]drm_detail - Reference to Content object details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillDRMObjectNumberProperty(
                                    JSON_DRM_DETAILS            *drm_detail,
                                    uint8_t                     *key,
                                    void                        **value,
                                    bool                        *skip_value)
{
    if (STRING_COMPARE(key, "price") == 0)
    {
        *value = &(drm_detail->price);
    }
    else if (STRING_COMPARE(key, "lastOfferEndDateTime") == 0)
    {
        *value = &(drm_detail->last_offer_enddatetime);
    }
    else if (STRING_COMPARE(key, "rentalDuration") == 0)
    {
        *value = &(drm_detail->rental_duration);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : FillDRMObjectBooleanProperty
******************************************************************************/
/*!
*  \brief         This function will fill drm object boolean property based
*                 on key comparison.
*
*  \param         [in]drm_detail - Reference to drm object details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillDRMObjectBooleanProperty(
                                JSON_DRM_DETAILS            *drm_detail,
                                uint8_t                     *key,
                                void                        **value,
                                bool                        *skip_value)
{
    if (STRING_COMPARE(key, "isIppv") == 0)
    {
        *value = &(drm_detail->is_ippv);
    }
    else if (STRING_COMPARE(key, "isOppv") == 0)
    {
        *value = &(drm_detail->is_oppv);
    }
    else if (STRING_COMPARE(key, "isSubscription") == 0)
    {
        *value = &(drm_detail->is_subscription);
    }
    else if (STRING_COMPARE(key, "isDrmFree") == 0)
    {
        *value = &(drm_detail->is_drmFree);
    }
    else if (STRING_COMPARE(key, "isIsu") == 0)
    {
        *value = &(drm_detail->isISU);
    }
    else if (STRING_COMPARE(key, "hasFecm") == 0)
    {
        *value = &(drm_detail->has_fecm);
    }
    else if (STRING_COMPARE(key, "isBundle") == 0)
    {
        *value = &(drm_detail->is_bundle);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : FillContentObjectInfo
******************************************************************************/
/*!
*  \brief         This function will fill content object information based
*                 on key comparison.
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]catalog_item - Reference to Catalog Item details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS FillContentObjectInfo(
                                    uint8_t                    *json,
                                    uint32_t                   json_length,
                                    uint32_t                   *ui_index,
                                    JSON_CONTENT_DETAILS       *content_detail,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;

    if (STRING_COMPARE(key, "parentalRating") == 0)
    {
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &(content_detail->parental_details),
                                                    JSON_PARSE_FillParentalRatingDetails))))
        {
            JPU_LOG(("JSON_BASE_ReadObject() failed for content with 0x%08X", status));
        }
        else
        {
            *value = NULL;
        }
    }
    else if (STRING_COMPARE(key, "contentNdsDrmAttributes") == 0)
    {
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &(content_detail->drm),
                                                    JSON_PARSE_FillDRMObject))))
        {
            JPU_LOG(("JSON_BASE_ReadObject() failed for viewed with 0x%08X", status));
        }
        else
        {
            *value = NULL;
        }
    }
    else
    {
        *skip_value = TRUE;
        status = SYSTEM_STATUS_OK;
    }

    return (status);
}

/******************************************************************************
*  Function Name : FillCatalogItemObjectInfo
******************************************************************************/
/*!
*  \brief         This function will fill catalog item object information based
*                 on key comparison.
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]catalog_item - Reference to Catalog Item details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS FillCatalogItemObjectInfo(
                                    uint8_t                    *json,
                                    uint32_t                   json_length,
                                    uint32_t                   *ui_index,
                                    JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;

    if (STRING_COMPARE(key, "content") == 0)
    {
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &(catalog_item->content),
                                                    JSON_PARSE_FillContentObject))))
        {
            JPU_LOG(("JSON_BASE_ReadObject() failed for content with 0x%08X", status));
        }
        else
        {
            *value = NULL;
        }
    }
    else if (STRING_COMPARE(key, "channel") == 0)
    {
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &(catalog_item->channel),
                                                    JSON_PARSE_FillServiceDetails))))
        {
            JPU_LOG(("JSON_BASE_ReadObject() failed for service with 0x%08X", status));
        }
        else
        {
            *value = NULL;
        }
    }
    else if (STRING_COMPARE(key, "viewed") == 0)
    {
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                    json,
                                                    json_length,
                                                    ui_index,
                                                    &(catalog_item->viewed),
                                                    JSON_PARSE_FillViewed))))
        {
            JPU_LOG(("JSON_BASE_ReadObject() failed for viewed with 0x%08X", status));
        }
        else
        {
            *value = NULL;
        }
    }
    else
    {
        *skip_value = TRUE;
        status = SYSTEM_STATUS_OK;
    }

    return (status);
}

/******************************************************************************
*  Function Name : FillCatalogItemArrayInfo
******************************************************************************/
/*!
*  \brief         This function will fill catalog item array information based
*                 on key comparison.
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]catalog_item - Reference to Catalog Item details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS FillCatalogItemArrayInfo(
                                    uint8_t                    *json,
                                    uint32_t                   json_length,
                                    uint32_t                   *ui_index,
                                    JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                                    uint8_t                    *key,
                                    void                       **value,
                                    bool                       *skip_value)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;

    if (STRING_COMPARE(key, "notificationHandles") == 0)
    {
        catalog_item->num_of_notification_handles = CATALOG_ITEM_MAX_NOTIFICATION_HANDLES;
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadStringArray(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            &(catalog_item->num_of_notification_handles),
                                                            &(catalog_item->notificationHandles[0])))))
        {
            JPU_LOG(("JSON_PARSER_UTIL_API_ReadStringArray() failed with 0x%08X", status));
        }
        else
        {
            *value = NULL;
        }
    }
    else
    {
        *skip_value = TRUE;
        status = SYSTEM_STATUS_OK;
    }

    return (status);
}

/******************************************************************************
*  Function Name : FillContentObjectStringProperty
******************************************************************************/
/*!
*  \brief         This function will fill content object string property based
*                 on key comparison.
*
*  \param         [in]content_detail - Reference to Content object details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillContentObjectStringProperty(
                                JSON_CONTENT_DETAILS       *content_detail,
                                uint8_t                    *key,
                                void                       **value,
                                bool                       *skip_value)
{
    if (STRING_COMPARE(key, "id") == 0)
    {
        *value = &(content_detail->id);
    }
    else if (STRING_COMPARE(key, "instanceId") == 0)
    {
        *value = &(content_detail->instance_id);
    }
    else if (STRING_COMPARE(key, "channel") == 0)
    {
        *value = &(content_detail->channel_details);
    }
    else if (STRING_COMPARE(key, "shortSynopsis") == 0)
    {
        *value = &(content_detail->synopsis);
    }
    else if (STRING_COMPARE(key, "videoFormat") == 0)
    {
        *value = &(content_detail->video_format);
    }
    else if (STRING_COMPARE(key, "aspectRatio") == 0)
    {
        *value = &(content_detail->aspect_ratio);
    }
    else if (STRING_COMPARE(key, "longSynopsis") == 0)
    {
        *value = &(content_detail->long_synopsis);
    }
    else if (STRING_COMPARE(key, "audioType") == 0)
    {
        *value = &(content_detail->audio_type);
    }
    else if (STRING_COMPARE(key, "userNibbles") == 0)
    {
        *value = &(content_detail->user_nibbles);
    }
    else if (STRING_COMPARE(key, "title") == 0)
    {
        *value = &(content_detail->title);
    }
    else if (STRING_COMPARE(key, "type") == 0)
    {
        *value = &(content_detail->type);
    }
    else if (STRING_COMPARE(key, "usage") == 0)
    {
        *value = &(content_detail->usage);
    }
    else if (STRING_COMPARE(key, "source") == 0)
    {
        *value = &(content_detail->source);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : FillContentObjectNumberProperty
******************************************************************************/
/*!
*  \brief         This function will fill content object number property based
*                 on key comparison.
*
*  \param         [in]content_detail - Reference to Content object details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillContentObjectNumberProperty(
                                JSON_CONTENT_DETAILS       *content_detail,
                                uint8_t                    *key,
                                void                       **value,
                                bool                       *skip_value)
{
    if (STRING_COMPARE(key, "eventId") == 0)
    {
        *value = &(content_detail->event_id);
    }
    else if (STRING_COMPARE(key, "productionYear") == 0)
    {
        *value = &(content_detail->production_year);
    }
    else if (STRING_COMPARE(key, "idExpiry") == 0)
    {
        *value = &(content_detail->id_expiry);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : FillContentObjectBooleanProperty
******************************************************************************/
/*!
*  \brief         This function will fill content object number property based
*                 on key comparison.
*
*  \param         [in]content_detail - Reference to Content object details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillContentObjectBooleanProperty(
                                JSON_CONTENT_DETAILS       *content_detail,
                                uint8_t                    *key,
                                void                       **value,
                                bool                       *skip_value)
{
    if (STRING_COMPARE(key, "adult") == 0)
    {
        *value = &(content_detail->adult);
    }
    else if (STRING_COMPARE(key, "isCatchUp") == 0)
    {
        *value = &(content_detail->catch_up);
    }
    else if (STRING_COMPARE(key, "subtitlesHardOfHearing") == 0)
    {
        *value = &(content_detail->subtitles_HOH);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : FillContentObjectArrayInfo
******************************************************************************/
/*!
*  \brief         This function will fill content object array information based
*                 on key comparison.
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]ui_index - present index of JSON data being parsed
*                 [in]content_detail - Reference to Content details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS FillContentObjectArrayInfo(
                                            uint8_t                    *json,
                                            uint32_t                   json_length,
                                            uint32_t                   *ui_index,
                                            JSON_CONTENT_DETAILS       *content_detail,
                                            uint8_t                    *key,
                                            void                       **value,
                                            bool                       *skip_value)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;

    if (STRING_COMPARE(key, "genres") == 0)
    {
        content_detail->num_genres = CONTENT_DETAIL_MAX_GENRES;
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadStringArray(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            &(content_detail->num_genres),
                                                            &(content_detail->genres[0])))))
        {
            JPU_LOG(("JSON_PARSER_UTIL_API_ReadStringArray() for genres failed"));
        }
        else
        {
            *value = NULL;
        }
    }
    else if (STRING_COMPARE(key, "audioLanguages") == 0)
    {
        content_detail->num_audio_langs = CONTENT_DETAIL_MAX_AUDIO_LANGS;
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadStringArray(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            &(content_detail->num_audio_langs),
                                                            &(content_detail->audio_languages[0])))))
        {
            JPU_LOG(("JSON_PARSER_UTIL_API_ReadStringArray() for audio langs failed"));
        }
        else
        {
            *value = NULL;
        }
    }
    else if (STRING_COMPARE(key, "subtitleLanguages") == 0)
    {
        content_detail->num_subtitle_langs = CONTENT_DETAIL_MAX_SUBTITLE_LANGS;
        if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadStringArray(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            &(content_detail->num_subtitle_langs),
                                                            &(content_detail->subtitle_languages[0])))))
        {
            JPU_LOG(("JSON_PARSER_UTIL_API_ReadStringArray() for subtitle langs failed"));
        }
        else
        {
            *value = NULL;
        }
    }
    else if(STRING_COMPARE(key, "media") == 0)
    {

       content_detail->num_media_list = CONTENT_DETAIL_MAX_MEDIA_LIST;
       if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObjectArray(
                                                            json,
                                                            json_length,
                                                            ui_index,
                                                            &(content_detail->num_media_list),
                                                            &(content_detail->media_list[0]),
                                                            sizeof(JSON_MEDIA_LIST_DETAILS),
                                                            JSON_PARSE_FillMediaListDetails))))
       {
            JPU_LOG(("JSON_PARSER_UTIL_API_ReadStringArray() for Media List failed"));
       }
       else
       {
            *value = NULL;
       }
    }
    else
    {
         *skip_value = TRUE;
         status = SYSTEM_STATUS_OK;
    }

    return (status);
}

/******************************************************************************
*  Function Name : FillCatalogItemStringProperty
******************************************************************************/
/*!
*  \brief         This function will fill catalog item string property based
*                 on key comparison.
*
*  \param         [in]catalog_item - Reference to Catalog Item details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillCatalogItemStringProperty(
                            JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                            uint8_t                    *key,
                            void                       **value,
                            bool                       *skip_value)
{
    if (STRING_COMPARE(key, "bookingType") == 0)
    {
        *value = &(catalog_item->booking_type);
    }
    else if (STRING_COMPARE(key, "title") == 0)
    {
        *value = &(catalog_item->title);
    }
    else if (STRING_COMPARE(key, "contentId") == 0)
    {
        *value = &(catalog_item->content_id);
    }
    else if (STRING_COMPARE(key, "startTime") == 0)
    {
        *value = &(catalog_item->start_time);
    }
    else if (STRING_COMPARE(key, "channelId") == 0)
    {
        *value = &(catalog_item->channel_id);
    }
    else if (STRING_COMPARE(key, "type") == 0)
    {
        *value = &(catalog_item->type);
    }
    else if (STRING_COMPARE(key, "state") == 0)
    {
        *value = &(catalog_item->state);
    }
    else if (STRING_COMPARE(key, "recurrence") == 0)
    {
        *value = &(catalog_item->recurrence);
    }
    else if (STRING_COMPARE(key, "uri") == 0)
    {
        *value = &(catalog_item->uri);
    }
    else if (STRING_COMPARE(key, "scheduleInstance") == 0)
    {
        *value = &(catalog_item->schedule_instance);
    }
    else if (STRING_COMPARE(key, "bookingStartTime") == 0)
    {
        *value = &(catalog_item->booking_start_time);
    }
    else if (STRING_COMPARE(key, "pvr") == 0)
    {
        *value = &(catalog_item->pvr);
    }
    else if (STRING_COMPARE(key, "seriesId") == 0)
    {
        *value = &(catalog_item->series_id);
    }
    else if (STRING_COMPARE(key, "recordingId") == 0)
    {
        *value = &(catalog_item->recording_id);
    }
    else if (STRING_COMPARE(key, "contentPlayUri") == 0)
    {
        *value = &(catalog_item->content_play_uri);
    }
    else if (STRING_COMPARE(key, "duration") == 0)
    {
        *value = &(catalog_item->duration);
    }
    else if (STRING_COMPARE(key, "bookingDuration") == 0)
    {
        *value = &(catalog_item->booking_duration);
    }
    else if (STRING_COMPARE(key, "error") == 0)
    {
        *value = &(catalog_item->error_code);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : FillCatalogItemNumberProperty
******************************************************************************/
/*!
*  \brief         This function will fill catalog item number property based
*                 on key comparison.
*
*  \param         [in]catalog_item - Reference to Catalog Item details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillCatalogItemNumberProperty(
                            JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                            uint8_t                    *key,
                            void                       **value,
                            bool                       *skip_value)
{
    if (STRING_COMPARE(key, "priority") == 0)
    {
        *value = &(catalog_item->priority);
    }
    else if (STRING_COMPARE(key, "sizeOnDisk") == 0)
    {
        *value = &(catalog_item->size_on_disk);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : FillCatalogItemBooleanProperty
******************************************************************************/
/*!
*  \brief         This function will fill catalog item boolean property based
*                 on key comparison.
*
*  \param         [in]catalog_item - Reference to Catalog Item details.
*                 [in]Key - key of the JSON element to be read
*                 [in/out]value- Value of the JSON element
*                 [in/out]skip - Whether to skip the element
*
*  \return        None
******************************************************************************/
static void FillCatalogItemBooleanProperty(
                                JSON_CATALOG_ITEM_DETAILS  *catalog_item,
                                uint8_t                    *key,
                                void                       **value,
                                bool                       *skip_value)
{
    if (STRING_COMPARE(key, "keep") == 0)
    {
        *value = &(catalog_item->keep);
    }
    else if (STRING_COMPARE(key, "lock") == 0)
    {
        *value = &(catalog_item->lock);
    }
    else if (STRING_COMPARE(key, "playable") == 0)
    {
        *value = &(catalog_item->playable);
    }
    else if (STRING_COMPARE(key, "partialContent") == 0)
    {
        *value = &(catalog_item->partial_content);
    }
    else if (STRING_COMPARE(key, "bookingPending") == 0)
    {
        *value = &(catalog_item->booking_pending);
    }
    else
    {
        *skip_value = TRUE;
    }
}

/******************************************************************************
*  Function Name : JSON_PARSE_FillMediaListDetails
******************************************************************************/
/*
*  \brief         This function will parse PPSC bookings catalog item response , parental rating object within content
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
*  \return        SYSTEM_STATUS_NOT_OK  -   Failed to process
*                 SYSTEM_STATUS_OK      -   Processed successfully.
******************************************************************************/
static SYSTEM_STATUS JSON_PARSE_FillMediaListDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value)
{
    
    JSON_MEDIA_LIST_DETAILS     *media_list = (((JSON_MEDIA_LIST_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;    

    if ((JVT_STRING== value_type) && (STRING_COMPARE(key, "uri") == 0))
    {
        *value = &(media_list->uri);
    }
    else if ((JVT_STRING== value_type) && (STRING_COMPARE(key, "classification") == 0))
    {
        *value = &(media_list->media_type);
    }
    else if ((JVT_STRING== value_type) && (STRING_COMPARE(key, "mimeType") == 0))
    {
        *value = &(media_list->mime_type);
    }
    else if ((JVT_BOOLEAN== value_type) && (STRING_COMPARE(key, "adult") == 0))
    {
        *value = &(media_list->adult);
    }    
    else
    {
        *skip_value = TRUE;
    }

    return (SYSTEM_STATUS_OK);
}

/******************************************************************************
*  Function Name : JSON_PARSE_FillParentalRatingDetails
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response , parental rating object within content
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
static SYSTEM_STATUS JSON_PARSE_FillParentalRatingDetails(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value)
{
    SYSTEM_STATUS               status = SYSTEM_STATUS_NOT_OK;
    JSON_PARENTAL_DETAILS       *parental_rating = (((JSON_PARENTAL_DETAILS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if ((JVT_STRING== value_type) &&
        (STRING_COMPARE(key, "scheme") == 0))
    {
        *value = &(parental_rating->scheme);
    }
    else if ((JVT_NUMBER == value_type) &&
             (STRING_COMPARE(key, "rating") == 0))
    {
        *value = &(parental_rating->rating);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

