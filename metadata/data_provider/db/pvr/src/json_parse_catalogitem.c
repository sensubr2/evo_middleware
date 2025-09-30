/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Evolution PVR Metadata
*  Task/Module Name  : PVR
*  File Name         : json_parse_catalogitem.c
*  Author            : Raviteja K
*  Originated        : 24/11/2014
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
#include "xtvtypes.h"
#include "ucos.h"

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
#include "rtc.h"
#include "content_util.h"
#include "dp_db_planner.h"

/*DP includes*/
#include "dp_api.h"
#include "dp_xtvutil.h"
#include "pvr_internal.h"
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "cdvr_notification_hdl_tb.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
#include "json_parse_catalogitem.h"
#include "pvr_parse_catalog_item_util.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define JPU_LOG(_X_)

#define JSON_CTLGITEM_NUM_NOTIFICATION_TB_PROPERTIES    3  /* Number of properties to be inserted for Notification handle table */
#define JSON_CTLGITEM_MAX_UNIQUE_CDVR_CONTENT_ENTRIES   1  /* Maximum number of unique CDVR Content entries. */

static void JSON_InitialiseCatalogItem(
                            void *              object);


static SYSTEM_STATUS JSON_PARSE_FillRootObject(
                            uint8_t *           json,
                            uint32_t            json_length,
                            uint32_t *          ui_index,
                            void *              base_object,
                            uint32_t            object_index,
                            uint8_t *           key,
                            JSON_VALUE_TYPE     value_type,
                            void **             value,
                            bool *              skip_value);

static void UpdateContentIDAndInstanceIDInContentElement(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBP_CONTENT_ELEMENT         *content_element,
                                       uint8_t                     *content_id,
                                       uint8_t                     *instance_id);
static void UpdateContentInfoInContentElement(
                            uint8_t                     *json,
                            JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                            DBP_CONTENT_ELEMENT         *content_element,
                            DVB_EVENT_REF               *p_event_ref);
static void UpdateTimeInContentElement(
                          uint8_t             *json,
                          JSON_STRING_OBJECT  *time_obj,
                          DBP_CONTENT_ELEMENT *content_element,
                          uint32_t            prop_type);
static void UpdateDurationInContentElement(
                                  uint8_t             *json,
                                  JSON_STRING_OBJECT  *duration_obj,
                                  DBP_CONTENT_ELEMENT *content_element,
                                  uint32_t             prop_type);
static SYSTEM_STATUS UpdateContentURIInContentElement(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBP_CONTENT_ELEMENT         *content_element,
                                       uint8_t                     *content_uri);
static void UpdateCatalogItemStateInContentElement(
                                     uint8_t                     *json,
                                     JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                     DBP_CONTENT_ELEMENT         *content_element);

static SYSTEM_STATUS UpdateBookingInfoInContentElement(
                                             uint8_t                     *json,
                                             JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                             DBP_CONTENT_ELEMENT         *content_element,
                                             DBP_DB_TYPE                 *p_db_type);
static void UpdateContentGenreInContentElement(
                                     uint8_t                     *json,
                                     JSON_STRING_OBJECT          *genre_obj,
                                     DBP_CONTENT_ELEMENT         *content_element);
static void UpdateSeriedIDInContentElement(
                                      uint8_t             *json,
                                      JSON_STRING_OBJECT  *series_id_obj,
                                      DBP_CONTENT_ELEMENT *content_element);

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static SYSTEM_STATUS InsertNotificationHandlesTo_NH_TB(
                                         uint8_t                     *json,
                                         JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                         ULONG                        program_id);
static SYSTEM_STATUS CheckCDVRContentMultiEntriesInPlannerDB(uint8_t    *content_uri,
                                                             uint32_t   uri_len);

extern uint32_t MDM_UtilsGetHash(const char* string);
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

/******************************************************************************
*  Function Name : UpdateContentIDAndInstanceIDInContentElement
******************************************************************************/
/*!
*  \brief         This function will extract content id and instance id strings
*                 from schedule instance and update to content element.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]content_element - Content element reference.
*                 [in]content_id - Content ID string.
*                 [in]instance_id - Instance ID string.
*
*  \return        None
******************************************************************************/
static void UpdateContentIDAndInstanceIDInContentElement(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBP_CONTENT_ELEMENT         *content_element,
                                       uint8_t                     *content_id,
                                       uint8_t                     *instance_id)
{
    uint8_t             *sch_inst_str = NULL;
    uint8_t             *skip_char_str = NULL;
    uint16_t            contentid_len = 0;
    uint16_t            instanceid_len = 0;
    uint32_t            str_len = 0U;
    SYSTEM_STATUS       l_status = SYSTEM_STATUS_OK;

    if (catalogItem->schedule_instance.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        sch_inst_str = PVRMalloc(catalogItem->schedule_instance.length+1);

        if (NULL != sch_inst_str)
        {
            MEMSET_TO_ZERO(sch_inst_str, catalogItem->schedule_instance.length+1);
            str_len = catalogItem->schedule_instance.length+1;
            l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                json,
                                                &(catalogItem->schedule_instance),
                                                sch_inst_str,
                                                &str_len);
            if (SYSTEM_STATUS_OK == l_status)
            {
                skip_char_str = (UBYTE *)strchr((char *)sch_inst_str,JSON_CTLGITEM_SCHED_INST_SEPERATOR);

                if (NULL != skip_char_str)
                {
                    contentid_len = skip_char_str - sch_inst_str;
                    /* Subtract skip char length and content id length */
                    instanceid_len = catalogItem->schedule_instance.length - contentid_len - JSON_CTLGITEM_SCHED_INST_SEPERATOR_LEN;
                    /*Skip the schedule instance seperator*/
                    skip_char_str++;

                    MEMORY_COPY(content_id, sch_inst_str, contentid_len);

                    MEMORY_COPY(instance_id, skip_char_str, instanceid_len);

                    JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(content_element->content_property,
                                                           EMD_PLANNER_PROP_CONTENTID,
                                                           content_id, contentid_len,
                                                           content_element->num_of_properties);

                    JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(content_element->content_property,
                                                           EMD_PLANNER_PROP_INSTANCE_ID,
                                                           instance_id, instanceid_len,
                                                           content_element->num_of_properties);
                }
                else
                {
                    JPU_LOG(("No skip character found sch_inst_str [%s]", sch_inst_str));
                }
            }
            PVRFree(sch_inst_str);
            sch_inst_str = NULL;
        }
        else
        {
            JPU_LOG(("Failed to Allocate memory"));
        }
    }
}

/******************************************************************************
*  Function Name : UpdateContentInfoInContentElement
******************************************************************************/
/*!
*  \brief         This function will extract content information from Catalog item
*                 details and update to content element.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]content_element - Content element reference.
*                 [in]p_event_ref - Event Reference to be updated.
*
*  \return        None
******************************************************************************/
static void UpdateContentInfoInContentElement(
                            uint8_t                     *json,
                            JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                            DBP_CONTENT_ELEMENT         *content_element,
                            DVB_EVENT_REF               *p_event_ref)
{
    JSON_CONTENT_DETAILS    *content = &(catalogItem->content);

    /* Parental Rating */
    if (JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(content->parental_details.rating)))
    {
        JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                              EMD_PLANNER_PROP_PARENTAL_RATING,
                                              xint64_t_low(&(content->parental_details.rating)),
                                              content_element->num_of_properties);
    }

    /* DVB Event reference */
    (void)JSON_PARSE_GetEventReference(json, catalogItem, p_event_ref);

    /* Genre */
    if (content->num_genres > JSON_CTLGITEM_INVALID_ARRAY_LENGTH)
    {
        UpdateContentGenreInContentElement(json, &(content->genres[0]), content_element);
    }
}

/******************************************************************************
*  Function Name : UpdateContentGenreInContentElement
******************************************************************************/
/*!
*  \brief         This function will extract Genre information from Genre Object
*                 details and update to content element.
*
*  \param         [in]json - PPS response.
*                 [in]genre_obj - Genre Object details.
*                 [in]content_element - Content element reference.
*
*  \return        None
******************************************************************************/
static void UpdateContentGenreInContentElement(
                                     uint8_t                     *json,
                                     JSON_STRING_OBJECT          *genre_obj,
                                     DBP_CONTENT_ELEMENT         *content_element)
{
    uint8_t                *genre_str = NULL;
    uint8_t                *skip_char_str = NULL;
    uint8_t                genre_len = 0;
    uint8_t                genre = 0;
    uint32_t               str_len = 0U;
    SYSTEM_STATUS          l_status = SYSTEM_STATUS_OK;

    if (genre_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        genre_str = PVRMalloc(genre_obj->length+1);

        if (NULL != genre_str)
        {
            MEMSET_TO_ZERO(genre_str, genre_obj->length+1);
            str_len = genre_obj->length+1;
            l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                        json,
                                                        genre_obj,
                                                        genre_str,
                                                        &str_len);

            if (SYSTEM_STATUS_OK == l_status)
            {
                skip_char_str = (UBYTE *)strchr((char *)genre_str,JSON_CTLGITEM_GENRE_SUBGENRE_SEPERATOR);

                if (NULL != skip_char_str)
                {
                    genre_len = skip_char_str - genre_str;
                }
                else
                {
                    genre_len = genre_obj->length;
                }
                genre_str[genre_len] = '\0';

                genre = (uint8_t)strtol((char *)genre_str, NULL, JSON_CTLGITEM_BASE_16);

                JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                                      EMD_PLANNER_PROP_GENRE,
                                                      genre,
                                                      content_element->num_of_properties);
            }
            PVRFree(genre_str);
            genre_str = NULL;
        }
        else
        {
            JPU_LOG(("Failed to Allocate memory"));
        }
    }
}

/******************************************************************************
*  Function Name : UpdateContentURIInContentElement
******************************************************************************/
/*!
*  \brief         This function will get PVR Item URI from Catalog item details
*                 and update the same with content element.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]content_element - Content element reference.
*                 [in]content_uri - Content URI reference.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS UpdateContentURIInContentElement(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBP_CONTENT_ELEMENT         *content_element,
                                       uint8_t                     *content_uri)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    uint32_t               str_len = 0U;

    if (catalogItem->uri.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        MEMSET_TO_ZERO(content_uri, catalogItem->uri.length+1);
        str_len = catalogItem->uri.length+1;
        return_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                        json,
                                                        &(catalogItem->uri),
                                                        content_uri,
                                                        &str_len);

        if (SYSTEM_STATUS_OK == return_status)
        {
            JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(content_element->content_property,
                                                   EMD_PLANNER_PROP_CONTENT_URI,
                                                   content_uri, catalogItem->uri.length,
                                                   content_element->num_of_properties);
        }
    }

    return return_status;
}

/******************************************************************************
*  Function Name : UpdateBookingInfoInContentElement
******************************************************************************/
/*!
*  \brief         This function will convert PPSC booking info like type, booking
*                 type to DB Booking type and will be updated to content element.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]content_element - Content element reference.
*                 [in/out]p_db_type - Database type reference.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS UpdateBookingInfoInContentElement(
                                             uint8_t                     *json,
                                             JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                             DBP_CONTENT_ELEMENT         *content_element,
                                             DBP_DB_TYPE                 *p_db_type)
{
    DBP_BOOKING_TYPE         booking_type = DBP_BOOKING_TYPE_EXPLICIT;
    uint8_t                  *type_str = NULL;
    uint8_t                  *booking_type_str = NULL;
    uint8_t                  *recurrence_str = NULL;
    SYSTEM_STATUS            return_status = SYSTEM_STATUS_NOT_OK;

    if ((catalogItem->type.length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (catalogItem->booking_type.length > JSON_CTLGITEM_INVALID_STRING_LENGTH))
    {
        type_str = &json[catalogItem->type.start_index];
        booking_type_str = &json[catalogItem->booking_type.start_index];
        recurrence_str = &json[catalogItem->recurrence.start_index];

        (*p_db_type) = PVRDB_DB_TYPE_PLANNER;
        return_status = SYSTEM_STATUS_OK;

        if ((!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_LINEAR_RECORDING, catalogItem->type.length)) ||
            (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalogItem->type.length)))
        {
            if (!MEMORY_COMPARE(booking_type_str,JSON_CTLGITEM_PPSC_BOOKING_TYPE_EVENT, catalogItem->booking_type.length))
            {
                if ((!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalogItem->type.length)) ||
                    (!MEMORY_COMPARE(recurrence_str,JSON_CTLGITEM_PPSC_RECURRENCE_SERIES, catalogItem->recurrence.length)))
                {
                    booking_type |= DBP_BOOKING_TYPE_SERIES;
                }
                JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                                      EMD_PLANNER_PROP_STRATEGY_RECORD,
                                                      TRUE, content_element->num_of_properties);
            }
            else if (!MEMORY_COMPARE(booking_type_str,JSON_CTLGITEM_PPSC_BOOKING_TYPE_TIME, catalogItem->booking_type.length))
            {
                JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                                      EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                                      TRUE, content_element->num_of_properties);
                if (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalogItem->type.length))
                {
                    booking_type |= DBP_BOOKING_TYPE_RECURRING;
                }
            }
        }
        else if (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_REMINDER, catalogItem->type.length))
        {
            JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                                  EMD_PLANNER_PROP_STRATEGY_REMIND,
                                                  TRUE, content_element->num_of_properties);
        }

        UpdateCatalogItemStateInContentElement(json, catalogItem, content_element);

        JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                              EMD_PLANNER_PROP_BOOKING_TYPE,
                                              booking_type, content_element->num_of_properties);
    }

    return return_status;
}

/******************************************************************************
*  Function Name : UpdateCatalogItemStateInContentElement
******************************************************************************/
/*!
*  \brief         This function will convert PPSC Catalog item state to booking
*                 status & content status and will be updated to content element.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]content_element - Content element reference.
*
*  \return        None
******************************************************************************/
static void UpdateCatalogItemStateInContentElement(
                                     uint8_t                     *json,
                                     JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                     DBP_CONTENT_ELEMENT         *content_element)
{
    uint8_t                 *item_state_str = NULL;
    DBP_BOOKING_STATUS      booking_status = DBP_BOOKING_STATUS_ENDED;
    DBP_CONTENT_STATUS      content_status = DBP_CONTENT_STATUS_NO_CONTENT;

    if (catalogItem->state.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        item_state_str = &json[catalogItem->state.start_index];

        /* Recording states are only handled. */
        if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_BOOKED, catalogItem->state.length))
        {
            booking_status = DBP_BOOKING_STATUS_BOOKED;
            content_status = DBP_CONTENT_STATUS_NO_CONTENT;
        }
        else if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_RECORDING, catalogItem->state.length))
        {
            booking_status = DBP_BOOKING_STATUS_IN_PROGRESS;
            content_status = DBP_CONTENT_STATUS_PARTIAL;
        }
        else if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_RECORDED, catalogItem->state.length))
        {
            booking_status = DBP_BOOKING_STATUS_ENDED;
            content_status = DBP_CONTENT_STATUS_ALL;
        }
        else if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_FAILED, catalogItem->state.length))
        {
            JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                                  EMD_PLANNER_PROP_IS_FAILED,
                                                  TRUE, content_element->num_of_properties);
        }
        else if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_DELETED, catalogItem->state.length))
        {
            JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                                  EMD_PLANNER_PROP_IS_DELETED,
                                                  TRUE, content_element->num_of_properties);
        }

        JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                              EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                              booking_status, content_element->num_of_properties);

        if (JPU_API_BOOLEAN_TRUE == catalogItem->partial_content)
        {
            content_status = DBP_CONTENT_STATUS_PARTIAL;
        }

        JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                              EMD_PLANNER_PROP_CONTENT_STATUS,
                                              content_status, content_element->num_of_properties);
    }
}

/******************************************************************************
*  Function Name : UpdateDurationInContentElement
******************************************************************************/
/*!
*  \brief         This function will parse PPSC duration string and convert to
*                 Duration in seconds (integer) and will be updated to content element.
*
*  \param         [in]json - PPS response.
*                 [in]duration_obj - Duration object details.
*                 [in]content_element - Content element reference.
*                 [in]prop_type - Planner Time property type.
*
*  \return        None
******************************************************************************/
static void UpdateDurationInContentElement(
                                  uint8_t             *json,
                                  JSON_STRING_OBJECT  *duration_obj,
                                  DBP_CONTENT_ELEMENT *content_element,
                                  uint32_t             prop_type)
{
    uint8_t                     *duration_str = NULL;
    uint32_t                    duration = 0;
    uint32_t                    dur_hours = 0;
    uint32_t                    dur_mins = 0;
    uint32_t                    dur_seconds = 0;
    SYSTEM_STATUS               l_status = SYSTEM_STATUS_OK;
    uint32_t                    str_len = 0U;

    if (duration_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        duration_str = PVRMalloc(duration_obj->length+1);
        if (NULL != duration_str)
        {
            MEMSET_TO_ZERO(duration_str, (duration_obj->length)+1);
            str_len = (duration_obj->length)+1;
            l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                        json,
                                                        duration_obj,
                                                        duration_str,
                                                        &str_len);

            if (SYSTEM_STATUS_OK == l_status)
            {
                sscanf((char *)duration_str, JSON_CTLGITEM_PPSC_DURATION_SCAN_STRING,
                                (unsigned int *)&(dur_hours),
                                (unsigned int *)&(dur_mins),
                                (unsigned int *)&(dur_seconds));

                duration = dur_hours * SECONDS_PER_HOUR + dur_mins * SECONDS_PER_MINUTE + dur_seconds;

                duration = duration * MILLISECS_PER_SEC;

                JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property, prop_type,
                                                      duration, content_element->num_of_properties);
            }
            PVRFree(duration_str);
            duration_str = NULL;
        }
        else
        {
            JPU_LOG(("Failed to Allocate memory"));
        }
    }
}

/******************************************************************************
*  Function Name : UpdateSeriedIDInContentElement
******************************************************************************/
/*!
*  \brief         This function will parse PPSC Series ID string and convert to
*                 an integer and will be updated to content element.
*
*  \param         [in]json - PPS response.
*                 [in]series_id_obj - Series ID object details.
*                 [in]content_element - Content element reference.
*
*  \return        None
******************************************************************************/
static void UpdateSeriedIDInContentElement(
                                  uint8_t             *json,
                                  JSON_STRING_OBJECT  *series_id_obj,
                                  DBP_CONTENT_ELEMENT *content_element)
{
    uint8_t                     *series_id_str = NULL;
    uint32_t                    series_id = INVALID_SERIES_ID;
    SYSTEM_STATUS               l_status = SYSTEM_STATUS_NOT_OK;
    uint32_t                    str_len = 0U;

    if (series_id_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        series_id_str = PVRMalloc(series_id_obj->length+1);
        if (NULL != series_id_str)
        {
            MEMSET_TO_ZERO(series_id_str, (series_id_obj->length)+1);
            str_len = (series_id_obj->length)+1;
            l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                        json,
                                                        series_id_obj,
                                                        series_id_str,
                                                        &str_len);

            if (SYSTEM_STATUS_OK == l_status)
            {
                if (JSON_CTLGITEM_MAX_SERIES_ID_SCAN_PROPERTIES == 
                        sscanf((char *)series_id_str,
                                 JSON_CTLGITEM_PPSC_SERIES_ID_SCAN_STRING,
                                 &series_id))
                {
                    JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                                          EMD_PLANNER_PROP_SERIES_ID,
                                                          series_id,
                                                          content_element->num_of_properties);
                }
            }
            PVRFree(series_id_str);
            series_id_str = NULL;
        }
        else
        {
            JPU_LOG(("Failed to Allocate memory"));
        }
    }
}

/******************************************************************************
*  Function Name : UpdateTimeInContentElement
******************************************************************************/
/*!
*  \brief         This function will parse PPSC Time string and convert to time
*                 date in seconds (from MJD) and will be updated to content element.
*
*  \param         [in]json - PPS response.
*                 [in]time_obj - Time object details.
*                 [in]content_element - Content element reference.
*                 [in]prop_type - Planner Time property type.
*
*  \return        None
******************************************************************************/
static void UpdateTimeInContentElement(
                          uint8_t             *json,
                          JSON_STRING_OBJECT  *time_obj,
                          DBP_CONTENT_ELEMENT *content_element,
                          uint32_t            prop_type)
{
    uint8_t             *time_str = NULL;
    uint32_t            year = 0;
    uint32_t            month = 0;
    uint32_t            day = 0;
    uint32_t            hour = 0;
    uint32_t            minute = 0;
    uint32_t            second = 0;
    SYSTEM_STATUS       l_status = SYSTEM_STATUS_OK;
    uint32_t            str_len = 0U;

    SYSTEMTIME_CLOCK_CALENDAR   clock_calendar;
    SYSTEMTIME_TIMEDATE         sys_time = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEM_STATUS               systime_status = SYSTEMTIME_STATUS_FAILED;

    if (time_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        time_str = PVRMalloc(time_obj->length+1);
        if (NULL != time_str)
        {
            MEMSET_TO_ZERO(time_str, (time_obj->length)+1);
            str_len = (time_obj->length)+1;
            l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                        json,
                                                        time_obj,
                                                        time_str,
                                                        &str_len);

            if (SYSTEM_STATUS_OK == l_status)
            {
                sscanf((char *)time_str, JSON_CTLGITEM_PPSC_TIME_SCAN_STRING,
                                (unsigned int *)&year,
                                (unsigned int *)&month,
                                (unsigned int *)&day,
                                (unsigned int *)&hour,
                                (unsigned int *)&minute,
                                (unsigned int *)&second);

                clock_calendar.year = year;
                clock_calendar.month = month;
                clock_calendar.day = day;
                clock_calendar.hour = hour;
                clock_calendar.minute = minute;
                clock_calendar.second = second;

                systime_status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&clock_calendar, &sys_time);

                if (SYSTEMTIME_STATUS_OK == systime_status)
                {
                    JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element->content_property, prop_type,
                                                          sys_time, content_element->num_of_properties);
                }
            }
            PVRFree(time_str);
            time_str = NULL;
        }
        else
        {
            JPU_LOG(("Failed to Allocate memory"));
        }
    }
}

/******************************************************************************
*  Function Name : JSON_PARSE_InsertCatalogItemToPlannerDB
******************************************************************************/
/*!
*  \brief         This function will insert parsed catalog items to Planner DB
*                 by mapping strings to appropriate enums/locators.
*
*  \param         [in]json - PPS response.
*                 [in]object - Json Catalog item details.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_PARSE_InsertCatalogItemToPlannerDB(
                                                uint8_t         *json,
                                                void            *object,
                                                void            *user_tag)
{
    DBP_CONTENT_PROPERTY        content_property[JSON_CTLGITEM_MAX_INSERTION_PROPERTIES] =
                                          {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT         content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    JSON_CATALOG_ITEM_DETAILS   *catalogItem = (JSON_CATALOG_ITEM_DETAILS *)object;
    uint8_t                     content_uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    ULONG                       program_id = DBP_INVALID_PROGRAM_ID;
    DBP_DB_TYPE                 db_type = PVRDB_DB_TYPE_PLANNER;
    uint8_t                     *content_id = NULL;
    uint8_t                     *instance_id = NULL;
    uint8_t                     *title = NULL;
    uint8_t                     *synopsis = NULL;
    uint8_t                     *channel_name = NULL;
    uint8_t                     *delivery_uri = NULL;
    SYSTEM_STATUS               return_status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS               insert_status = DP_API_STATUS_NOT_OK;
    DVB_EVENT_REF               event_ref = {0};
    ULONG                       length = 0;
    SYSTEM_STATUS               l_status = SYSTEM_STATUS_OK;
    uint32_t                    str_len = 0U;

    content_element.content_property = content_property;

    /* Booking Type, status */
    return_status = UpdateBookingInfoInContentElement(json, catalogItem, &content_element, &db_type);//check if db_type is anymore required?

    /* Generate Program ID */
    if ((SYSTEM_STATUS_IS_OK(return_status)) &&
        (XSTATUS_OK == DBP_GetPlannerProgramID(&program_id)))
    {
        /* Content URI */
        return_status = UpdateContentURIInContentElement(json, catalogItem, &content_element,content_uri);

        if (SYSTEM_STATUS_IS_OK(return_status))
        {
            /* Set Program ID */
            JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                                  EMD_PLANNER_PROP_PROGRAMID,
                                                  program_id,
                                                  content_element.num_of_properties);

            /* Title */
            if (catalogItem->title.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                length = catalogItem->title.length;
                title = PVRMalloc(length + 1);
                if (NULL != title)
                {
                    MEMSET_TO_ZERO(title, length + 1);
                    str_len = length + 1;
                    l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                            json,
                                                            &(catalogItem->title),
                                                            title,
                                                            &str_len);
                    if (SYSTEM_STATUS_OK == l_status)
                    {
                        JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_PLANNER_PROP_TITLE,
                                                               title, length,
                                                               content_element.num_of_properties);
                    }
                }
            }

            /* Synopsis */
            if (catalogItem->content.synopsis.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                length = catalogItem->content.synopsis.length;
                synopsis = PVRMalloc(length+ 1);
                if (NULL != synopsis)
                {
                    MEMSET_TO_ZERO(synopsis, length+ 1);
                    str_len = length+ 1;
                    l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                            json,
                                                            &(catalogItem->content.synopsis),
                                                            synopsis,
                                                            &str_len);
                    if (SYSTEM_STATUS_OK == l_status)
                    {
                        JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_PLANNER_PROP_SYNOPSIS,
                                                               synopsis, length,
                                                               content_element.num_of_properties);
                    }
                }
            }

            UpdateSeriedIDInContentElement(json, &(catalogItem->series_id), &content_element);

            /* Booking Start Time */
            UpdateTimeInContentElement(json, &(catalogItem->booking_start_time), &content_element, EMD_PLANNER_PROP_EVENT_START_TIME);
            UpdateTimeInContentElement(json, &(catalogItem->booking_start_time), &content_element, EMD_PLANNER_PROP_BOOKING_START_TIME);

            /* Booking Duration */
            UpdateDurationInContentElement(json, &(catalogItem->booking_duration), &content_element, EMD_PLANNER_PROP_DURATION);

            /* Recording Start Time */
            UpdateTimeInContentElement(json, &(catalogItem->start_time), &content_element, EMD_PLANNER_PROP_RECORDING_START_TIME);

            /* Recording Duration */
            UpdateDurationInContentElement(json, &(catalogItem->duration), &content_element, EMD_PLANNER_PROP_RECORD_DURATION);

            /* target type */
            JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                                  EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,
                                                  CU_CONTENT_SOURCE_PPS,
                                                  content_element.num_of_properties);

            content_id = PVRMalloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            instance_id = PVRMalloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            /* Content ID and Instance ID */
            if ((NULL != content_id) && (NULL != instance_id))
            {
                MEMSET_TO_ZERO(content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                MEMSET_TO_ZERO(instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                UpdateContentIDAndInstanceIDInContentElement(json, catalogItem, &content_element, content_id, instance_id);
            }

            /* Content information */
            UpdateContentInfoInContentElement(json, catalogItem, &content_element, &event_ref);

            DBP_UPDATE_PRIV_CONTENT_PROP(content_element.content_property,
                                         EMD_PLANNER_PROP_EVENT_REF,
                                         &event_ref, sizeof(event_ref),
                                         content_element.num_of_properties);

            /* Channel Number */
            if (JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(catalogItem->channel.logical_channel_number)))
            {

                JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                                      EMD_PLANNER_PROP_CHANNEL_NUMBER,
                                                      xint64_t_low(&(catalogItem->channel.logical_channel_number)),
                                                      content_element.num_of_properties);
            }

            /* Channel Name */
            if (catalogItem->channel.name.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                length = catalogItem->channel.name.length;
                channel_name = PVRMalloc(length+ 1);
                if (NULL != channel_name)
                {
                    MEMSET_TO_ZERO(channel_name, length+ 1);
                    str_len = length+ 1;
                    l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                            json,
                                                            &(catalogItem->channel.name),
                                                            channel_name,
                                                            &str_len);
                    if (SYSTEM_STATUS_OK == l_status)
                    {
                        JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_PLANNER_PROP_CHANNEL_NAME,
                                                               channel_name, length,
                                                               content_element.num_of_properties);
                    }
                }
            }

            /* Delivery URL */
            if (catalogItem->content_play_uri.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                length = catalogItem->content_play_uri.length;
                delivery_uri = PVRMalloc(length+ 1);
                if (NULL != delivery_uri)
                {
                    MEMSET_TO_ZERO(delivery_uri, length+ 1);
                    str_len = length+ 1;
                    l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                            json,
                                                            &(catalogItem->content_play_uri),
                                                            delivery_uri,
                                                            &str_len);
                    if (SYSTEM_STATUS_OK == l_status)
                    {
                        JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(content_element.content_property, EMD_PLANNER_PROP_DELIVERY_URL,
                                                               delivery_uri, length,
                                                               content_element.num_of_properties);
                    }
                }
            }

            /* Keep Flag */
            if (JPU_API_BOOLEAN_UNDEF != catalogItem->keep)
            {
                JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                                      EMD_PLANNER_PROP_KEEP_FLAG,
                                                      catalogItem->keep,
                                                      content_element.num_of_properties);
            }

            /* Default property for DB */
            JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                                  EMD_PLANNER_PROP_IS_SHOW,
                                                  TRUE, content_element.num_of_properties);

            /* Insert into DB */
            insert_status = DBP_InsertDVRContent(&content_element, 1U, &program_id);

            JPU_LOG(("Inserted Catalog item - status 0x%x", insert_status));

            if (DP_API_STATUS_OK == insert_status)
            {
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
                /* If TMS update inserts CDVR catalog item before CDVR cache inserts the item
                   then duplicate entry needs to be removed. */
                if (FALSE == CheckCDVRContentMultiEntriesInPlannerDB(content_uri,
                                                                     catalogItem->uri.length))
                {
                    /* Insert notification handles of catalog item into NH TB. */
                    insert_status = InsertNotificationHandlesTo_NH_TB(json, catalogItem, program_id);
                    if (DP_API_STATUS_OK != insert_status)
                    {
                        JPU_LOG(("Failed to Insert Notification handles 0x%x", insert_status));
                        return_status = SYSTEM_STATUS_NOT_OK;
                    }
                }
                else
                {
                    content_element.content_property = &content_property;
                    content_element.num_of_properties = 0;

                    DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                                EMD_PLANNER_PROP_PROGRAMID,
                                                program_id,
                                                content_element.num_of_properties);

                    if (DP_API_STATUS_OK != DBP_DeleteDVRContent(&content_element, NULL))
                    {
                        JPU_LOG(("Failed to Delete duplicate Catalog item"));
                    }
                }
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */
            }
            else
            {
                JPU_LOG(("Failed to Insert Catalog item - status 0x%x", insert_status));
                return_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            JPU_LOG(("Failed to update content URI 0x%x", return_status));
        }
    }
    else
    {
        JPU_LOG(("Failed to update booking info or program id creation 0x%x", return_status));
    }

    if (NULL != content_id)
    {
        PVRFree(content_id);
        content_id = NULL;
    }

    if (NULL != instance_id)
    {
        PVRFree(instance_id);
        instance_id = NULL;
    }

    if (NULL != title)
    {
        PVRFree(title);
        title = NULL;
    }

    if (NULL != synopsis)
    {
        PVRFree(synopsis);
        synopsis = NULL;
    }

    if (NULL != channel_name)
    {
        PVRFree(channel_name);
        channel_name = NULL;
    }

    if (NULL != delivery_uri)
    {
        PVRFree(delivery_uri);
        delivery_uri = NULL;
    }

    return return_status;
}

/******************************************************************************
*  Function Name : JSON_InitialiseCatalogItem
******************************************************************************/
/*!
*  \brief         This function will initialise catalog item structure
*
*  \param         [in/out]obect - Pointer to object structure which needs to be initialised
*
*  \return        void
******************************************************************************/
static void JSON_InitialiseCatalogItem(
                            void *              object)
{
    JSON_CATALOG_ITEM_DETAILS       *catalog_item = (JSON_CATALOG_ITEM_DETAILS *)object;

    MEMSET_TO_ZERO(object, sizeof(JSON_CATALOG_ITEM_DETAILS));

    catalog_item->priority = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->size_on_disk = JSON_PARSER_UTIL_INVALID_INT;

    catalog_item->keep = JPU_API_BOOLEAN_UNDEF;
    catalog_item->lock = JPU_API_BOOLEAN_UNDEF;
    catalog_item->playable = JPU_API_BOOLEAN_UNDEF;
    catalog_item->partial_content = JPU_API_BOOLEAN_UNDEF;
    catalog_item->booking_pending = JPU_API_BOOLEAN_UNDEF;

    catalog_item->content.production_year = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->content.event_id = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->content.star_rating = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->content.parental_details.rating = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->content.id_expiry = JSON_PARSER_UTIL_INVALID_INT;

    catalog_item->channel.logical_channel_number = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->viewed.last_position = JSON_PARSER_UTIL_INVALID_INT;

    catalog_item->content.drm.is_ippv = JPU_API_BOOLEAN_UNDEF;
    catalog_item->content.drm.is_oppv = JPU_API_BOOLEAN_UNDEF;
    catalog_item->content.drm.is_subscription = JPU_API_BOOLEAN_UNDEF;
    catalog_item->content.drm.is_drmFree = JPU_API_BOOLEAN_UNDEF;
    catalog_item->content.drm.isISU = JPU_API_BOOLEAN_UNDEF;
    catalog_item->content.drm.has_fecm = JPU_API_BOOLEAN_UNDEF;
    catalog_item->content.drm.is_bundle = JPU_API_BOOLEAN_UNDEF;
    catalog_item->content.drm.rental_duration = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->content.drm.price = JSON_PARSER_UTIL_INVALID_INT;
    catalog_item->content.drm.last_offer_enddatetime = JSON_PARSER_UTIL_INVALID_INT;
}

/******************************************************************************
*  Function Name : JSON_PARSE_FillRootObject
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response and update total and next page uri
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
static SYSTEM_STATUS JSON_PARSE_FillRootObject(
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
    SYSTEM_STATUS          status = SYSTEM_STATUS_NOT_OK;
    JSON_ROOT_OBJECT       *root_object = (((JSON_ROOT_OBJECT *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if ((JVT_NUMBER == value_type) &&
        (STRING_COMPARE(key, "total") == 0))
    {
        *value = &(root_object->total);
    }
    else if ((JVT_NUMBER == value_type) &&
             (STRING_COMPARE(key, "count") == 0))
    {
        *value = &(root_object->count);
    }
    else if ((JVT_STRING == value_type) &&
             (STRING_COMPARE(key, "nextPage") == 0))
    {
        *value = &(root_object->next_page_uri);
    }
    else if ((JVT_STRING == value_type) &&
             (STRING_COMPARE(key, "previousPage") == 0))
    {
        *value = &(root_object->prev_page_uri);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_ParseCatalogItem
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response
*                 and invoke object dump callback for each parsed object.
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in]json_dump_callback - function called after parsing is completed.
*                 [in/out]item_count - number of catalog item parsed.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_ParseCatalogItem(
                    uint8_t *                   json,
                    uint32_t                    json_length,
                    void *                      user_tag,
                    JSON_DUMP_OBJECT_CALLBACK   json_dump_callback,
                    uint32_t                    *item_count)
{
    SYSTEM_STATUS               status = SYSTEM_STATUS_NOT_OK;
    JSON_CATALOG_ITEM_DETAILS   catalog_item = {{0U}};

    if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ExtractRootElementArray (
                                                json,
                                                json_length,
                                                (uint8_t *)"body",
                                                &catalog_item,
                                                item_count,
                                                user_tag,
                                                JSON_InitialiseCatalogItem,
                                                JSON_PARSE_FillCatalogItem,
                                                json_dump_callback))))
    {
        JPU_LOG(("JSON_PARSER_UTIL_API_ReadObject() for header object failed with 0x%08X", status));
    }
    else
    {
        status = SYSTEM_STATUS_OK;
        JPU_LOG(("Item count = [%d]", *item_count));
    }

    return (status);
}

/******************************************************************************
*  Function Name : JSON_ParseMDMCatalogItem
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response
*                 and invoke object dump callback for parsed object.
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in]json_dump_callback - function called after parsing is completed.
*                 [in/out]item_count - number of catalog item parsed.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_ParseMDMCatalogItem(
                    uint8_t *                   json,
                    uint32_t                    json_length,
                    void *                      user_tag,
                    JSON_DUMP_OBJECT_CALLBACK   json_dump_callback,
                    uint32_t                    *item_count)
{
    SYSTEM_STATUS               status = SYSTEM_STATUS_NOT_OK;
    JSON_CATALOG_ITEM_DETAILS   catalog_item = {{0U}};
    uint32_t                    ui_index = 0U;

    memset(&catalog_item, 0x00, sizeof(JSON_CATALOG_ITEM_DETAILS));

    if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                    json,
                                                    json_length,
                                                    &ui_index,
                                                    &(catalog_item),
                                                    JSON_PARSE_FillCatalogItem))))
    {
        JPU_LOG(("JSON_BASE_ReadObject() failed for catalog with 0x%08X", status));
    }
    else
    {
        json_dump_callback(json, &(catalog_item), user_tag);
    }

    return (status);
}


/******************************************************************************
*  Function Name : JSON_GetTotalAndPageURI
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response
*                 and get total and next page uri
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]total - total number of catalogItems in server.
*                 [in/out]item_count - number of catalog item parsed.
*                 [in/out]next_page_uri - next page uri
*                 [in/out]prev_page_uri - next page uri
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_GetTotalAndPageURI(
                    uint8_t *                   json,
                    uint32_t                    json_length,
                    uint32_t *                  total,
                    uint32_t *                  item_count,
                    uint8_t **                  next_page_uri,
                    uint8_t **                  prev_page_uri)
{

    SYSTEM_STATUS               status = SYSTEM_STATUS_NOT_OK;
    uint32_t                    ui_index = 0U;
    JSON_ROOT_OBJECT            root_object = {0U};
    uint8_t                     *l_page_uri = NULL;
    uint32_t                    str_len = 0U;

    if (!SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                                            json,
                                                            json_length,
                                                            &ui_index,
                                                            &root_object,
                                                            JSON_PARSE_FillRootObject))))
    {
        JPU_LOG(("JSON_PARSER_UTIL_API_ReadObject() for root object failed with 0x%08X", status));
    }
    else
    {
        *item_count = xint64_t_low(&(root_object.count));
        *total = xint64_t_low(&(root_object.total));
        l_page_uri = PVRMalloc(root_object.next_page_uri.length+1);
        if (NULL != l_page_uri)
        {
            MEMSET_TO_ZERO(l_page_uri, root_object.next_page_uri.length+1);
            str_len = root_object.next_page_uri.length+1;
            status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(root_object.next_page_uri),
                                                    l_page_uri,
                                                    &str_len);
            *next_page_uri = l_page_uri;
        }

        l_page_uri = PVRMalloc(root_object.prev_page_uri.length+1);
        if (NULL != l_page_uri)
        {
            MEMSET_TO_ZERO(l_page_uri, root_object.prev_page_uri.length+1);
            str_len = root_object.prev_page_uri.length+1;
            status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(root_object.prev_page_uri),
                                                    l_page_uri,
                                                    &str_len);
            *prev_page_uri = l_page_uri;
        }
    }

    return status;

}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
/******************************************************************************
*  Function Name : InsertNotificationHandlesTo_NH_TB
******************************************************************************/
/*!
*  \brief         This function will insert each notification handle associated
*                 with catalog item, generated hash key and program id of 
*                 catalog item
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]program_id - Program ID of catalog item.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS InsertNotificationHandlesTo_NH_TB(
                                         uint8_t                     *json,
                                         JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                         ULONG                        program_id)
{
    DBP_CDVR_NH_TB_ELEMENT   cdvr_nh_element;
    DBP_CDVR_NH_TB_PROPERTY  cdvr_property_list[JSON_CTLGITEM_NUM_NOTIFICATION_TB_PROPERTIES];
    SYSTEM_STATUS            return_status = SYSTEM_STATUS_NOT_OK;
    uint32_t                 hdl_indx = 0;
    uint32_t                 num_props = 0;
    uint32_t                 nh_hash_key = 0;
    UBYTE                    *nh_str = NULL;
    ULONG                    nh_str_len = 0;

    if (JSON_CTLGITEM_INVALID_ARRAY_LENGTH != catalogItem->num_of_notification_handles)
    {
        for (hdl_indx = 0;hdl_indx < catalogItem->num_of_notification_handles;hdl_indx++)
        {
            return_status = SYSTEM_STATUS_NOT_OK;
            num_props = 0;

            nh_str_len = catalogItem->notificationHandles[hdl_indx].length;

            if (JSON_CTLGITEM_INVALID_STRING_LENGTH != nh_str_len)
            {
                nh_str = PVRMalloc(nh_str_len+1);

                if (NULL != nh_str)
                {
                    MEMSET_TO_ZERO(nh_str, nh_str_len + 1);
                    MEMORY_COPY(nh_str,
                                &json[catalogItem->notificationHandles[hdl_indx].start_index],
                                nh_str_len);

                    nh_hash_key = MDM_UtilsGetHash((const char *)nh_str);
                    JPU_LOG(("Notification hdl [%s] hash key %lu program id %lu", nh_str, nh_hash_key, program_id));

                    cdvr_property_list[num_props].property_id = DBP_CDVR_NH_TB_PROPERTY_ID_HASHKEY;
                    cdvr_property_list[num_props].property_value.integer_value = nh_hash_key;
                    num_props++;

                    cdvr_property_list[num_props].property_id = DBP_CDVR_NH_TB_PROPERTY_ID_NOTIFICATION_HANDLE;
                    cdvr_property_list[num_props].property_value.str_value.char_value = nh_str;
                    cdvr_property_list[num_props].property_value.str_value.length = nh_str_len;
                    num_props++;

                    cdvr_property_list[num_props].property_id = DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID;
                    cdvr_property_list[num_props].property_value.integer_value = program_id;
                    num_props++;

                    cdvr_nh_element.num_of_properties = num_props;
                    cdvr_nh_element.element_property = (DBP_CDVR_NH_TB_PROPERTY *)cdvr_property_list;

                    return_status = DBP_CDVR_NH_TB_InsertElement(&cdvr_nh_element);

                    PVRFree(nh_str);
                    nh_str = NULL;
                }
                else
                {
                    JPU_LOG(("Failed to allocate nh string memory"));
                }
            }
            else
            {
                JPU_LOG(("Invalid notification handle string length"));
            }

            if (!SYSTEM_STATUS_IS_OK(return_status))
            {
                JPU_LOG(("Failed to insert notification hdl indx[%lu] status 0x%x",hdl_indx, return_status));
                break;
            }
        }
    }
    else
    {
        JPU_LOG(("Invalid number of notification handles"));
    }

    return return_status;
}

/******************************************************************************
*  Function Name : CheckCDVRContentMultiEntriesInPlannerDB
******************************************************************************/
/*!
*  \brief         This function will check if multiple entries of CDVR content
*                 by searching based on content uri.
*
*  \param         [in]content_uri - URI of Catalog item.
*                 [in]uri_len - Length of Item URI.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static BOOLEAN CheckCDVRContentMultiEntriesInPlannerDB(uint8_t    *content_uri,
                                                       uint32_t   uri_len)
{
    DBP_CONTENT_PROPERTY  content_property =INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT   filter_content = INITIALIZE_DBP_CONTENT_ELEMENT;
    BOOLEAN               multiple_entries = FALSE;
    SYSTEM_STATUS         lstatus = DP_API_STATUS_NOT_OK;
    ULONG                 content_count = 0;

    filter_content.content_property = &content_property;

    JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(filter_content.content_property,
                                           EMD_PLANNER_PROP_CONTENT_URI,
                                           content_uri, uri_len,
                                           filter_content.num_of_properties);

    lstatus = DBP_GetContentCount(&filter_content, &content_count);

    if ((DP_API_STATUS_OK == lstatus) &&
        (content_count > JSON_CTLGITEM_MAX_UNIQUE_CDVR_CONTENT_ENTRIES))
    {
        JPU_LOG(("Multiple entries[%lu] exist with uri [%s]", content_count, content_uri));
        multiple_entries = TRUE;
    }

    return multiple_entries;
}
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

