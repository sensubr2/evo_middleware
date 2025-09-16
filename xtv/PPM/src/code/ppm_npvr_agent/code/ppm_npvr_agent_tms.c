/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_npvr_agent_tms.c
 *       Author       : Shrinivas Kamath,
 *       Created      : 4/18/2015 03:39:48 PM
 *       Originated   :
 *       Description  : nPVR TMS interactions.
 *
 ******************************************************************************/

/* Standard Includes */
#include <stdint.h>
#include <string.h>
#include <nds/xstd.h>

/* HDI Includes */
#include "type.h"
#include "device.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "ppsc_api.h"

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
#include "json_parse_catalogitem.h"
#include "pvr_parse_catalog_item_util.h"
#include "cdvr_notification_hdl_tb.h"

#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_client.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_dp.h"
#include "ppm_npvr_agent_db.h"
#include "ppm_npvr_agent_util.h"
#include "ppm_npvr_agent_pps_query.h"
#include "ppm_log.h"
#include "ppm_npvr_agent_tms.h"

#define MEMORY_COMPARE(ptr1, ptr2, n)   memcmp((void *)ptr1, (const void *)ptr2, (size_t)n)

typedef struct _PPM_DP_REC_STATUS_MAP
{
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_VALUE      tms_state_update;
    uint32_t                                                    dp_rec_booking_status;
    uint32_t                                                    dp_content_status;
    PPM_API_RECORD_NOTIFICATION_TYPE                            ppm_rec_notification_type;
} PPM_DP_REC_STATUS_MAP;

/* This map table is formed by looking at existing method PVR_MapEventStatus */
static const PPM_DP_REC_STATUS_MAP g_ppm_dp_rec_status_map[] = {
    {PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_BOOKED,      DBP_BOOKING_STATUS_BOOKED,      DBP_CONTENT_STATUS_NO_CONTENT,   PPM_API_RECORD_NOTIFICATION_TYPE_START},
    {PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_RECORDING,   DBP_BOOKING_STATUS_IN_PROGRESS, DBP_CONTENT_STATUS_PARTIAL,      PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED},
    {PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_RECORDED,    DBP_BOOKING_STATUS_ENDED,       DBP_CONTENT_STATUS_ALL,          PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED},
    {PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_FAILED,      DBP_BOOKING_STATUS_SUSPENDED,   DBP_CONTENT_STATUS_NO_CONTENT,   PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED}
};

/* @brief : Check if TMS message has to be processed */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_validateMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS     *tms_msg_info);

/* @breif : Trigger PPS query to get catalog item from notification handle
            that was received along with TMS message. */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_TriggerNHQuery(
                                uint8_t                                         *tms_msg,
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS     *tms_msg_info);

/* @brief : PPS Response for query by notification handle request */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_NHQueryResponse(
                                PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE             request_handle,
                                PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RESP            *query_response);

/* @brief : Process TMS message in PPM context */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS     *tms_msg_info,
                                void                                            *json_body,
                                JSON_CATALOG_ITEM_DETAILS                       *catalog_item,
                                uint32_t                                        prog_id);

/* @brief : Insert PPS item to DB */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_InsertPPSItemToDB(
                                uint8_t                                         *json_body,
                                JSON_CATALOG_ITEM_DETAILS                       *catalog_item,
                                uint32_t                                        *prog_id);

/* @brief : Insert PPS item to notification handler DB */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_InsertNotificationHandleToDB(
                                void                                            *json_body,
                                JSON_CATALOG_ITEM_DETAILS                       *catalog_item,
                                uint32_t                                         prog_id);

/* @brief : Update cache DB with TMS update (both record state and catalog propery updates) */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_UpdateMsgUpdateDB(
                                PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE               *tms_update,
                                uint32_t                                         prog_id);

/* @brief : Notify record state update to all registered PPM clients */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_NotifyRecordStateUpdate(
                                PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE               *tms_update,
                                uint8_t                                         *content_identifier);

/* @brief : Notify catalog property updates to all registered PPM clients */
static PPM_INT_STATUS PPM_nPVRAgent_TMS_NotifyCatalogPropertyUpdate(
                                PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE               *tms_update,
                                uint8_t                                         *content_identifier);

/* @brief : Get PPM booking properties (TYPE, STRATEGY, RECURRENCE) from PPS catalog item */
static PPM_INT_STATUS PPM_UTIL_GetBookingPropsByPPSCatalogItem(
                                uint8_t                                         *json,
                                JSON_CATALOG_ITEM_DETAILS                       *catalogItem,
                                PPM_API_BOOKING_TYPE                            *booking_type,
                                PPM_API_BOOKING_STRATEGY                        *booking_strategy,
                                PPM_API_BOOKING_RECURRENCE                      *recurrence);

static PPM_INT_STATUS PPM_nPVRAgent_GetBookingTypeFromCatalogItem(
                                void                            *json_body,
                                JSON_CATALOG_ITEM_DETAILS       *catalog_item,
                                PPM_API_BOOKING_TYPE            *booking_type,
                                PPM_API_BOOKING_STRATEGY        *booking_strategy,
                                PPM_API_BOOKING_RECURRENCE      *recurrence
                                );

/* @brief : Delete by program ID only in Notification handle DB         */
static PPM_INT_STATUS PPM_UTIL_DeleteNotificationHandles(uint32_t prog_id);

extern uint32_t MDM_UtilsGetHash(const char* string);

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_NotifyCatalogPropertyUpdate
******************************************************************************/
/*!
*  \brief         Notify catalog property updates to all registered PPM clients.
*
*  \param[in]     tms_update - Parsed TMS message.
*  \param[in]     content_identifier - PVR content identifier of update event.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_NotifyCatalogPropertyUpdate(
                                PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE  *tms_update,
                                uint8_t                        *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_API_UPDATE_NOTIFICATION_INFO update_info = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_NotifyCatalogPropertyUpdate"));
    PPM_LOG_FN_ENTRY();

    do
    {
        PPM_LOG_INFO(("property update to PPM = [%d]", tms_update->property));

        update_info.event_notification_type = PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED;

        switch (tms_update->property)
        {
         case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_KEEP:
            update_info.data.property_changed = PPM_API_PROPERTY_CHANGED_KEEP_FLAG;
            break;

         case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_START_TIME:
            update_info.data.property_changed = PPM_API_PROPERTY_CHANGED_START_TIME;
            break;

         case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_DURATION:
            update_info.data.property_changed = PPM_API_PROPERTY_CHANGED_DURATION;
            break;

         default:
            int_status = PPM_INT_STATUS_FEATURE_NOT_SUPPORTED;
            break;
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            break;
        }

        PPM_NotifyUpdateEvent(content_identifier, &update_info);

    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_UpdateMsgUpdateDB
******************************************************************************/
/*!
*  \brief         Update cache DB with TMS update.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     prog_id - row id of event in cacbe DB to be updated.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_UpdateMsgUpdateDB(
                                PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE  *tms_update,
                                uint32_t                        prog_id)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    uint32_t l_index = 0;

    DBP_CONTENT_PROPERTY filter_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_PROPERTY update_property[PPM_DP_PROCESS_TWO_PROP] =
                                           {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT filter_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT update_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_UpdateMsgUpdateDB"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* Delete content from cache DB if its a rec state updated to RECORDED */
        if ((PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE == tms_update->property)
             && ((PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_RECORDED == tms_update->value.state)
                 || (PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_DELETED == tms_update->value.state)
                 || (PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_FAILED == tms_update->value.state)))
        {
            int_status = PPM_UTIL_DeleteNotificationHandles(prog_id);
            int_status |= PPM_UTIL_DeleteDVRContent(prog_id);
            break;
        }

        filter_element.content_property = &filter_property;
        update_element.content_property = update_property;

        DBP_UPDATE_INT_CONTENT_PROP(filter_element.content_property,
                                    EMD_PLANNER_PROP_PROGRAMID, prog_id,
                                    filter_element.num_of_properties);

        switch (tms_update->property)
        {
         case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE:
            for (l_index = 0; l_index  < NELEMENTS(g_ppm_dp_rec_status_map);
                 l_index++)
            {
                if (tms_update->value.state == g_ppm_dp_rec_status_map[l_index].tms_state_update)
                {
                    PPM_LOG_INFO(("Found @ index = [%d]", l_index));
                    break;
                }
            }

            if (l_index < NELEMENTS(g_ppm_dp_rec_status_map))
            {
                DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                            EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                            g_ppm_dp_rec_status_map[l_index].dp_rec_booking_status,
                                            update_element.num_of_properties);

                DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                            EMD_PLANNER_PROP_CONTENT_STATUS,
                                            g_ppm_dp_rec_status_map[l_index].dp_content_status,
                                            update_element.num_of_properties);
            }
            else
            {
                int_status = PPM_INT_STATUS_NOT_OK;
                PPM_LOG_ERROR(("Failed to map record status TMS state update = [%d]",
                               tms_update->value.state));
            }
            break;

         case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_KEEP:
             DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                         EMD_PLANNER_PROP_KEEP_FLAG,
                                         tms_update->value.keep,
                                         update_element.num_of_properties);
            break;

         case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_START_TIME:
             DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                         EMD_PLANNER_PROP_RECORDING_START_TIME,
                                         tms_update->value.start_time,
                                         update_element.num_of_properties);
            break;

         case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_DURATION:
             DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                         EMD_PLANNER_PROP_RECORD_DURATION,
                                         SECONDS_TO_MILLISECONDS(tms_update->value.duration),
                                         update_element.num_of_properties);
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_IS_VIEWED:
            DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                        EMD_PLANNER_PROP_IS_VIEWED,
                                        tms_update->value.is_viewed,
                                        update_element.num_of_properties);
            break;
         default:
            int_status = PPM_INT_STATUS_FEATURE_NOT_SUPPORTED;
            break;
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unknown / Failed to map TMS Msg property = [%d]",
                           tms_update->property));
            break;
        }

        status = DBP_UpdateDVRContent(&filter_element, &update_element, 1U);
        int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(status);
    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_NotifyRecordStateUpdate
******************************************************************************/
/*!
*  \brief         Notify record state update to all registered PPM clients.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     content_identifier - content identifier of event for which
*                                      record stae update occured.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_NotifyRecordStateUpdate(
                                PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE  *tms_update,
                                uint8_t                        *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_RECORD_NOTIFICATION_TYPE rec_notification_type = PPM_API_RECORD_NOTIFICATION_TYPE_START;
    uint32_t l_index = 0;
    bool found = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_NotifyRecordStateUpdate"));
    PPM_LOG_FN_ENTRY();

    for (l_index = 0; l_index  < NELEMENTS(g_ppm_dp_rec_status_map);
         l_index++)
    {
        if (tms_update->value.state == g_ppm_dp_rec_status_map[l_index].tms_state_update)
        {
            PPM_LOG_INFO(("Found @ index = [%d]", l_index));
            found = true;
            break;
        }
    }

    if (found)
    {
        rec_notification_type =
            g_ppm_dp_rec_status_map[l_index].ppm_rec_notification_type;

        PPM_NotifyRecordEvent(content_identifier, rec_notification_type,
                              PPM_API_RECORD_REASON_START);
        int_status = PPM_INT_STATUS_OK;
    }
    else
    {
        int_status = PPM_INT_STATUS_NOT_OK;
        PPM_LOG_ERROR(("Failed to map record status TMS record update = [%d]",
                       tms_update->value.state));
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_GetBookingPropsByPPSCatalogItem
******************************************************************************/
/*!
*  \brief         Get PPM booking properties (TYPE, STRATEGY, RECURRENCE) from
*                 PPS catalog item.
*
*  \param[in]     json - json data received from PPS.
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[out]    booking_type - booking type from PPS catalog item.
*  \param[out]    booking_strategy - booking strategy type from PPS catalog item.
*  \param[out]    recurrence - booking recurrence type from PPS catalog item.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
static PPM_INT_STATUS PPM_UTIL_GetBookingPropsByPPSCatalogItem(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                PPM_API_BOOKING_TYPE           *booking_type,
                                PPM_API_BOOKING_STRATEGY       *booking_strategy,
                                PPM_API_BOOKING_RECURRENCE     *recurrence)
{
    PPM_INT_STATUS          int_status = PPM_INT_STATUS_OK;
    uint8_t                *type_str = NULL;
    uint8_t                *booking_type_str = NULL;
    uint8_t                *recurrence_str = NULL;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_GetBookingPropsByPPSCatalogItem"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == json) || (NULL == catalogItem) || (NULL == booking_type)
        || (NULL == booking_strategy) || (NULL == recurrence))
    {
        PPM_LOG_ERROR(("Invalid Params"));
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_FN_EXIT((int_status));
        return (int_status);
    }

    type_str = &json[catalogItem->type.start_index];
    booking_type_str = &json[catalogItem->booking_type.start_index];
    recurrence_str = &json[catalogItem->recurrence.start_index];

    if ((!MEMORY_COMPARE(type_str, JSON_CTLGITEM_PPSC_TYPE_LINEAR_RECORDING, catalogItem->type.length))
         || (!MEMORY_COMPARE(type_str, JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalogItem->type.length)))
    {
        if (!MEMORY_COMPARE(booking_type_str, JSON_CTLGITEM_PPSC_BOOKING_TYPE_EVENT, catalogItem->booking_type.length))
        {
            if ((!MEMORY_COMPARE(type_str, JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalogItem->type.length))
                || (!MEMORY_COMPARE(recurrence_str, JSON_CTLGITEM_PPSC_RECURRENCE_SERIES, catalogItem->recurrence.length)))
            {
                /* Series Booking */
                *booking_type = PPM_API_BOOKING_TYPE_RECORD;
                *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
                *recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
            }
            else
            {
                /* Record Booking */
                *booking_type = PPM_API_BOOKING_TYPE_RECORD;
                *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
                *recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            }
        }
        else if (!MEMORY_COMPARE(booking_type_str, JSON_CTLGITEM_PPSC_BOOKING_TYPE_TIME, catalogItem->booking_type.length))
        {
            /* TBR Booking */
            *booking_type = PPM_API_BOOKING_TYPE_RECORD;
            *booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;

            /* Need to update frequency in case of TBR, recurrence may not be single always */
            *recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
        }
    }
    else if (!MEMORY_COMPARE(type_str, JSON_CTLGITEM_PPSC_TYPE_REMINDER, catalogItem->type.length))
    {
        /* Reminder Booking */
        *booking_type = PPM_API_BOOKING_TYPE_REMIND;
        *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
        *recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
    }
    else
    {
        int_status = PPM_INT_STATUS_NOT_OK;
        PPM_LOG_ERROR(("Invalid booking type string"));
    }

    PPM_LOG_INFO(("booking type = [%d], strategy = [%d], recurrence = [%d]",
                  *booking_type, *booking_strategy, *recurrence));

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_InsertPPSItemToDB
******************************************************************************/
/*!
*  \brief         Insert PPS catalog item to cache DB, on TMS added message.
*
*  \param[in]     json - Raw PPS catalog item in json format.
*  \param[in]     catalog_item - Parsed PPS catalog item.
*  \param[out]    prog_id - Row ID of cache DB, where PPS catalog item as inserted.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_InsertPPSItemToDB(
                                uint8_t                        *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                       *prog_id)
{
    PPM_INT_STATUS      int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       sstatus = SYSTEM_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_InsertPPSItemToDB"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* Adding of notification Handle taken care inside this API */
        sstatus =
            JSON_PARSE_InsertCatalogItemToPlannerDB(json_body, catalog_item, 0);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PPM_LOG_ERROR(("Insertion failed [%x]",sstatus));
            break;
        }

        if (PPM_INT_STATUS_OK !=
            PPM_DP_GetProgIDFromPPSCatalogItem(json_body, catalog_item,
                                               prog_id))
        {
            sstatus = SYSTEM_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Prog Id access failed [%x]",sstatus));
            break;
        }

        int_status = PPM_INT_STATUS_OK;

    } while (false);

    PPM_LOG_INFO(("TMS Add to DB status = [%x]", sstatus));

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_InsertNotificationHandleToDB
******************************************************************************/
/*!
*  \brief         Insert PPS catalog item to notification DB, on TMS added message.
*
*  \param[in]     json - Raw PPS catalog item in json format.
*  \param[in]     catalog_item - Parsed PPS catalog item.
*  \param[in]     prog_id - Row ID of cache DB, where PPS catalog item as inserted.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_InsertNotificationHandleToDB(
                                void                            *json_body,
                                JSON_CATALOG_ITEM_DETAILS       *catalog_item,
                                uint32_t                         prog_id)
{
    PPM_INT_STATUS          int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    SYSTEM_STATUS           sstatus = SYSTEM_STATUS_NOT_OK;
    DBP_CDVR_NH_TB_ELEMENT  tb_element = { 0, NULL };
    DBP_CDVR_NH_TB_PROPERTY element_property[PPM_DP_PROCESS_THREE_PROP] = {{0, {0}}};
    uint8_t                 num_props   = 0;
    uint32_t                key         = 0;
    uint8_t                 l_index     = 0;
    uint8_t                *nh_string   = NULL;
    JSON_STRING_OBJECT     *nh_ci_obj   = NULL;     /* notification handle catalog item obj */

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_InsertNotificationHandleToDB"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == json_body) || (NULL == catalog_item))
    {
        PPM_LOG_FN_EXIT((int_status));
        return (int_status);
    }

    for (l_index = 0; l_index < catalog_item->num_of_notification_handles; l_index++)
    {
        sstatus = SYSTEM_STATUS_NOT_OK;

        if (0 == catalog_item->notificationHandles[l_index].length)
        {
            PPM_LOG_ERROR(("Failed to insert notification handle indx[%lu] ", l_index));
            break;
        }

        nh_ci_obj = &(catalog_item->notificationHandles[l_index]);

        nh_string = PPM_Malloc(nh_ci_obj->length + 1);

        if (NULL == nh_string)
        {
            PPM_LOG_ERROR(("Malloc Failed for size [%lu] ",
                           catalog_item->notificationHandles[l_index].length));
            break;
        }

        memcpy(nh_string,
               &(((uint8_t *)json_body)[nh_ci_obj->start_index]), nh_ci_obj->length);

        key = MDM_UtilsGetHash((const char*)nh_string);

        element_property[num_props].property_id = DBP_CDVR_NH_TB_PROPERTY_ID_HASHKEY;
        element_property[num_props].property_value.integer_value = key;
        num_props++;

        element_property[num_props].property_id = DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID;
        element_property[num_props].property_value.integer_value = prog_id;
        num_props++;

        element_property[num_props].property_id = DBP_CDVR_NH_TB_PROPERTY_ID_NOTIFICATION_HANDLE;
        element_property[num_props].property_value.str_value.length = nh_ci_obj->length;
        element_property[num_props].property_value.str_value.char_value = nh_string;
        num_props++;

        tb_element.num_of_properties = num_props;
        tb_element.element_property = element_property;

        /* Hash key is maintained as primary key */
        sstatus = DBP_CDVR_NH_TB_InsertElement(&tb_element);

        PPM_SAFE_FREE(nh_string);
        num_props = 0;

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PPM_LOG_FATAL(("Failed to insert notification handle to db status = [%lu]",
                           sstatus));
            break;
        }
    }

    int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(sstatus);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_ProcessMsg
******************************************************************************/
/*!
*  \brief         Process TMS message in PPM context.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     json_body - valid if request triggered to server.
*  \param[in]     catalog_item - valid if request triggered to server.
*  \param[in]     prog_id - Event program id from cache DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS     *tms_msg_info,
                                void                           *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_ProcessMsg"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("TMS event_type = [%d]", tms_msg_info->event.event_type));

    switch (tms_msg_info->event.event_type)
    {
     case PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_ADDED:
        int_status =
            PPM_nPVRAgent_TMS_ProcessAddMsg(tms_msg_info, json_body,
                                            catalog_item, prog_id);
        break;
     case PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_DELETED:
        int_status =
            PPM_nPVRAgent_TMS_ProcessDelMsg(tms_msg_info, json_body,
                                            catalog_item, prog_id);
        break;
     case PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_UPDATED:
        int_status =
            PPM_nPVRAgent_TMS_ProcessUpdateMsg(tms_msg_info, json_body,
                                               catalog_item, prog_id);
        break;
     default:
        PPM_LOG_ERROR(("Unknown TMS update event type!"));
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_NHQueryResponse
******************************************************************************/
/*!
*  \brief         PPS Response for query by notification handle as a filter.
*
*  \param[in]     request_handle - PPS request handle for notification handle query.
*  \param[in]     query_response - PPS response for notification handle query.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_NHQueryResponse(
                                PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE         request_handle,
                                PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RESP       *query_response)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *tms_msg_info = NULL;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_NHQueryResponse"));
    PPM_LOG_FN_ENTRY();

    do
    {
        PPM_LOG_INFO(("NH response received request_handle = [%d]", request_handle));

        if ((NULL == query_response) || (NULL == query_response->query_user_tag))
        {
            PPM_LOG_FATAL(("Corruption in PPS Notification handle query response"));
            break;
        }

        tms_msg_info =
            (PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *)query_response->query_user_tag;

        if ((PPM_INT_STATUS_OK != query_response->status)
            || (NULL == query_response->json_body)
            || (NULL == query_response->catalog_item))
        {
            PPM_LOG_ERROR(("Invalid results / Failed response for PPS Notification handle "\
                           "query status = [%d]", query_response->status));
            break;
        }

        (void)PPM_DP_GetProgIDFromPPSCatalogItem(query_response->json_body,
                                                 query_response->catalog_item,
                                                 &prog_id);

        int_status =
            PPM_nPVRAgent_TMS_ProcessMsg(tms_msg_info,
                                         query_response->json_body,
                                         query_response->catalog_item,
                                         prog_id);
    } while (false);

    /* Clean up memory */
    PPM_SAFE_FREE(tms_msg_info);

    PPSC_API_DestroyJSONResponse(query_response->json_body);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_TriggerNHQuery
******************************************************************************/
/*!
*  \brief         Trigger PPS query to get catalog item from notification handle
*                 that was received along with TMS message.
*  \param[in]     tms_msg - Raw TMS message.
*  \param[in]     tms_msg_info - Parsed TMS message.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_TriggerNHQuery(
                                uint8_t                        *tms_msg,
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS     *tms_msg_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE request_handle = PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE_INVALID;
    PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *p_tms_msg_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_TriggerNHQuery"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* p_tms_msg_info is used as user tag for PPS request hence it cant be
           stack allocated, using heap allocation */
        p_tms_msg_info = PPM_Malloc(sizeof(PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS));

        if (NULL == p_tms_msg_info)
        {
            PPM_LOG_ERROR(("Malloc failure"));
            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
            break;
        }

        memcpy(p_tms_msg_info, tms_msg_info, sizeof(PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS));

        int_status =
            PPM_nPVRAgent_StartTMSUpdateQueryRequest(&(((uint8_t *)tms_msg)[tms_msg_info->notification_handle.start_index]),
                                                       tms_msg_info->notification_handle.length,
                                                       PPM_nPVRAgent_TMS_NHQueryResponse,
                                                       (PPM_API_USER_TAG)p_tms_msg_info,
                                                       &request_handle);
    } while (false);

    /* In case of failure clean up */
    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_SAFE_FREE(p_tms_msg_info);
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_validateMsg
******************************************************************************/
/*!
*  \brief         Check if TMS message has to be processed.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*
*  \return        PPM_INT_STATUS_OK - If TMS msg has to be processed.
*                 PPM_INT_STATUS_NOT_OK - If TMS msg need not be processed.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_TMS_validateMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS     *tms_msg_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE *tms_update = NULL;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_validateMsg"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (tms_msg_info->object_type != PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_LINEAR_RECORDING)
        {
            /* Presenly, PPM will process only RECORDING related updates PDL,
               REMINDER updates needs to be handeled in future */
            PPM_LOG_ERROR(("This event is not for LINEAR_RECORDING, object_type[%d]",
                            tms_msg_info->object_type));
            break;
        }

        /* All Added and Deleted TMS messages has to be processed and notified */
        if ((PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_ADDED == tms_msg_info->event.event_type)
            || (PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_DELETED == tms_msg_info->event.event_type))
        {
            int_status = PPM_INT_STATUS_OK;
            PPM_LOG_INFO(("TMS added / deleted message"));
            break;
        }
               /* NOT All update TMS messages has to be notified */
        else if (PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_UPDATED == tms_msg_info->event.event_type)
        {
            tms_update = &(tms_msg_info->event.event_info.update);
            switch (tms_update->property)
            {
             case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE:
             case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_KEEP:
             case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_START_TIME:
             case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_DURATION:
             case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_IS_VIEWED:
                int_status = PPM_INT_STATUS_OK;
                break;

             default:
                PPM_LOG_ERROR(("Unknown / Failed to identify TMS Update Msg tms_update_property = [%d]",
                               tms_update->property));
                int_status = PPM_INT_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            PPM_LOG_ERROR(("Unknown / Failed to identify TMS Update Msg tms_msg_info->event.event_type = [%d]",tms_msg_info->event.event_type));
        }
    } while (false);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_MsgHandler
******************************************************************************/
/*!
*  \brief         TMS message handler, in PPM context.
*
*  \param[in]     payload - TMS message payload of type PPM_TMS_EVENT_PAYLOAD.
*  \param[in]     payload_length  - TMS message payload size.
*
*  \return        None.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_MsgHandler(
                                const void                     *payload,
                                uint32_t                        payload_length)
{
    PPM_TMS_EVENT_PAYLOAD *tms_pl = (PPM_TMS_EVENT_PAYLOAD *) payload;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS tms_msg_info = { {0} };
    uint8_t *notification_handle = NULL;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_MsgHandler"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* 1. Validate payload */
        if ((NULL == payload) ||
            (0 == payload_length) ||
            (0 == tms_pl->msg_size) ||
            (NULL == tms_pl->tms_msg))
        {
            PPM_LOG_ERROR(("Received invalid tms_msg payload"));
            break;
        }

        /* 2. Parse TMS message */
        int_status =
            PPM_nPVRAgent_ParseTMSEventNotificationsPayload(tms_pl->tms_msg,
                                                            tms_pl->msg_size,
                                                            &tms_msg_info);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("TMS Event parsing failed!"));
            break;
        }

        /* 3. Check if update has to be notified to APP */
        int_status = PPM_nPVRAgent_TMS_validateMsg(&tms_msg_info);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("TMS Event validation failed, this msg is not "\
                           "required to be notified to APP, not processing"));
            break;
        }

        notification_handle =
                PPM_Malloc(tms_msg_info.notification_handle.length + 1);

        memcpy(notification_handle,
               &tms_pl->tms_msg[tms_msg_info.notification_handle.start_index],
               tms_msg_info.notification_handle.length);

        /* 4. Get program content identifier for tms notificatioh handle */
        int_status =
            PPM_DP_UTIL_GetProgramIDFromNH(notification_handle, &prog_id);

        if (DBP_INVALID_PROGRAM_ID == prog_id)
        {
            /* 4.1 If content identifier is not found execute PPS query to get catlog
                   item details given the notification handle */
            int_status =
                PPM_nPVRAgent_TMS_TriggerNHQuery(tms_pl->tms_msg, &tms_msg_info);
        }
        else if (tms_msg_info.event.event_type == PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_ADDED)
        {
            /* 4.2 Program id exists in notification handle DB and TMS ADD message  */
            /*     is notified, (this usecase is possibly during reboot scenario)   */
            /*     need not process this TMS event as cache DB is already updated.  */
            /*     However in case of DELETE, there is no way to know if the content*/
            /*     is present in DB, without uri, so process delete message always. */
            int_status = PPM_INT_STATUS_OK;
        }
        else
        {
            /* 4.3 Valid program id is found this implies it's an update or delete  */
            /*     message PPS catalog item is not required to be fetched, process  */
            /*     TMS message with NULL PPS catalog item.                          */
            int_status =
                PPM_nPVRAgent_TMS_ProcessMsg(&tms_msg_info, (void *)NULL, NULL,
                                              prog_id);
        }

        PPM_FREE(notification_handle);
    } while (false);

    PPM_SAFE_FREE(tms_pl->tms_msg);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_ProcessAddMsg
******************************************************************************/
/*!
*  \brief         Process TMS add message, manage DB interactions if any and
*                 PPM added event to clients.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - Event program id from cache DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessAddMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS      *tms_msg_info,
                                void                           *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id)
{
    PPM_INT_STATUS      int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    PPM_API_UPDATE_NOTIFICATION_INFO update_info = { 0 };
    uint8_t content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_ProcessAddMsg"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if ((NULL == tms_msg_info))
        {
            PPM_LOG_ERROR(("Invalid argument = [%p] [%p] [%p]",
                           tms_msg_info, catalog_item, json_body));
            break;
        }

        /* 01. Check program id. */
        if (DBP_INVALID_PROGRAM_ID == prog_id)
        {
            /* 1.1 Insert PPS catalog item to DB if program id is invalid */
            int_status =
                PPM_nPVRAgent_TMS_InsertPPSItemToDB(json_body, catalog_item,
                                                    &prog_id);
        }
        else
        {
            /* 1.2 Program is added to cache DB, however it is updated in
                   notification handle DB. Insert to NH DB */
            int_status =
                PPM_nPVRAgent_TMS_InsertNotificationHandleToDB(json_body, catalog_item,
                                                               prog_id);
        }

        /* 02. Notify ADDED / BOOKED to PPM clients */
        update_info.event_notification_type = PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED;

        int_status = PPM_nPVRAgent_GetBookingTypeFromCatalogItem(json_body, catalog_item,
                                                                 &update_info.data.booking_type.type,
                                                                 &update_info.data.booking_type.strategy,
                                                                 &update_info.data.booking_type.recurrence);

        int_status =
            PPM_DP_UTIL_GetPPSContentIdentifier(json_body, catalog_item,
                                                prog_id, content_identifier);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to create CI from PPS catalog item"));
            break;
        }

        PPM_NotifyUpdateEvent(content_identifier, &update_info);

    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_GetBookingTypeFromCatalogItem
******************************************************************************/
/*!
*  \brief         Get booking type from catalog item
*
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[out]    booking_type - booking type
*  \param[out]    booking_strategy - booking stratergy
*  \param[out]    recurrence - recurrence
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_GetBookingTypeFromCatalogItem(
                                void                            *json_body,
                                JSON_CATALOG_ITEM_DETAILS       *catalog_item,
                                PPM_API_BOOKING_TYPE            *booking_type,
                                PPM_API_BOOKING_STRATEGY        *booking_strategy,
                                PPM_API_BOOKING_RECURRENCE      *recurrence
                                )
{
    PPM_INT_STATUS           int_status = PPM_INT_STATUS_OK;
    uint8_t                  *type_str = NULL;
    uint8_t                  *booking_type_str = NULL;
    uint8_t                  *recurrence_str = NULL;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_GetBookingTypeFromCatalogItem"));
    PPM_LOG_FN_ENTRY();

    type_str = &json_body[catalog_item->type.start_index];
    booking_type_str = &json_body[catalog_item->booking_type.start_index];
    recurrence_str = &json_body[catalog_item->recurrence.start_index];

    if ((!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_LINEAR_RECORDING, catalog_item->type.length)) ||
        (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalog_item->type.length)))
    {
        *booking_type = PPM_API_BOOKING_TYPE_RECORD;
        if (!MEMORY_COMPARE(booking_type_str,JSON_CTLGITEM_PPSC_BOOKING_TYPE_EVENT, catalog_item->booking_type.length))
        {
            *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            if ((!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalog_item->type.length)) ||
                (!MEMORY_COMPARE(recurrence_str,JSON_CTLGITEM_PPSC_RECURRENCE_SERIES, catalog_item->recurrence.length)))
            {
                *recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
            }
            else
            {
                *recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            }
        }
        else if (!MEMORY_COMPARE(booking_type_str,JSON_CTLGITEM_PPSC_BOOKING_TYPE_TIME, catalog_item->booking_type.length))
        {
            *booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;  
            if (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalog_item->type.length))
            {
                *recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
            }
            else
            {
                *recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            }
        }
    }
    else if (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_REMINDER, catalog_item->type.length))
    {
        *booking_type = PPM_API_BOOKING_TYPE_REMIND;
        *booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
        *recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
    }
    else
    {
        int_status = PPM_INT_STATUS_NOT_OK;
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_ProcessDelMsg
******************************************************************************/
/*!
*  \brief         Delete entry from cache DB upon TMS delete message.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - Event program id from cache DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessDelMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS      *tms_msg_info,
                                void                           *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_UPDATE_NOTIFICATION_INFO update_event_info = { 0 };
    uint8_t content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_ProcessDelMsg"));
    PPM_LOG_FN_ENTRY();

    do
    {
        update_event_info.event_notification_type =
                                    PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED;

        /* 1. If content is VALID, & persisted in cache DB */
        if (prog_id != DBP_INVALID_PROGRAM_ID)
        {
            int_status =
                PPM_DP_GetPVRContentIdentifier(prog_id, content_identifier);

            int_status |=
                PPM_DP_GetBookingTypeByProgID(prog_id,
                                              &update_event_info.data.booking_type.type,
                                              &update_event_info.data.booking_type.strategy,
                                              &update_event_info.data.booking_type.recurrence);

            PPM_LOG_INFO(("Status of information fetching prog_id[%d] int_status[%d]",
                           prog_id, int_status));

            /* 1.1 Delete from Notification handle DB and cache DB */
            int_status |= PPM_UTIL_DeleteNotificationHandles(prog_id);
            int_status |= PPM_UTIL_DeleteDVRContent(prog_id);
        }
        else
        {
            /* 1.2 Content is not available in cache DB (possibly recorded content)
                   Get booking properties from PPS catalog item */
            int_status =
                PPM_DP_UTIL_GetPPSContentIdentifier(json_body, catalog_item,
                                                    prog_id, content_identifier);

            if (PPM_INT_STATUS_OK != int_status)
            {
                PPM_LOG_ERROR(("Failed to create CI"));
                break;
            }

            int_status =
                PPM_UTIL_GetBookingPropsByPPSCatalogItem(json_body, catalog_item,
                                                         &update_event_info.data.booking_type.type,
                                                         &update_event_info.data.booking_type.strategy,
                                                         &update_event_info.data.booking_type.recurrence);
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to DELETE DVR content / Failed to parse PPS catalog item for booking properties"));
            break;
        }

        /* 2. Notify to application */
        PPM_NotifyUpdateEvent(content_identifier, &update_event_info);

    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_nPVRAgent_TMS_ProcessUpdateMsg
******************************************************************************/
/*!
*  \brief         Update cache DB with TMS update and notify to APP / PPM clients.
*
*  \param[in]     tms_msg_info - Parsed TMS message.
*  \param[in]     json - json data received from PPS
*  \param[in]     catalog_item - Parsed json data markers, this has to be
*                                correlated with json data.
*  \param[in]     prog_id - Event program id from cache DB.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_TMS_ProcessUpdateMsg(
                                PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS      *tms_msg_info,
                                void                           *json_body,
                                JSON_CATALOG_ITEM_DETAILS      *catalog_item,
                                uint32_t                        prog_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE *tms_update = NULL;
    uint8_t content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_TMS_ProcessUpdateMsg"));
    PPM_LOG_FN_ENTRY();

    do
    {
        tms_update = &(tms_msg_info->event.event_info.update);

        int_status =
            PPM_DP_UTIL_GetPPSContentIdentifier(json_body, catalog_item,
                                                prog_id, content_identifier);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to get CI from PPS catalog item"));
            break;
        }

        if (prog_id != DBP_INVALID_PROGRAM_ID)
        {
            /* Content is present in cache DB, update content property */
            int_status =
                PPM_nPVRAgent_TMS_UpdateMsgUpdateDB(tms_update, prog_id);
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to Update DB"));
            break;
        }

        if (PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE == tms_update->property)
        {
            int_status =
                PPM_nPVRAgent_TMS_NotifyRecordStateUpdate(tms_update, content_identifier);
        }
        else
        {
            int_status =
                PPM_nPVRAgent_TMS_NotifyCatalogPropertyUpdate(tms_update, content_identifier);
        }

    } while (false);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_DeleteNotificationHandles
******************************************************************************/
/*!
*  \brief         Delete by program ID only in Notification handle DB
*
*  \param[in]     prog_id
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_UTIL_DeleteNotificationHandles(uint32_t prog_id)
{
    DBP_CDVR_NH_TB_PROPERTY element_property = {0, {0}};
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_DeleteNotificationHandles"));
    PPM_LOG_FN_ENTRY();

    element_property.property_id = DBP_CDVR_NH_TB_PROPERTY_ID_PROGRAM_ID;
    element_property.property_value.integer_value = prog_id;

    sstatus = DBP_CDVR_NH_TB_DeleteElement(&element_property);

    int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(sstatus);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

