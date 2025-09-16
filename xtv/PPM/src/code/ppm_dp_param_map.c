/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Mapping Interfaces Implementation
*  File Name           : ppm_dp_param_map.c
*  Author              : Rajendra
*  Originated          :
*
*  Description         : Implementation of data mapping from PPM to Data Provider
*
******************************************************************************/
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "time.h"
#include "xtvtypes.h"

/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apisienq.h"
#include "apirtc.h"
#include "content_util.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"

/* MSP Headers */
#include "mspif.h"


#include "dp_api.h"
#include "dp_db_planner.h"

#include "lpsapi_util.h"

/* PPM API Includes */
#include "apippm.h"

/* PPM  */
#include "ppm_internal.h"
#include "ppm_dp.h"
#include "ppm_dp_param_map.h"


/**
 * define variables
 */
#define INVALID_CARD_SLOT_NUMBER                (0xFFFFFFFF)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_TAG       (0x21)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH    (6)

/* Below Constants need to store the purchase History in NVRAM */
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#define FIRST_NVRAM_PPV_SLOT    (EPGE_NV_NUM_ALLOWED_BOOKINGS - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
#else
#define FIRST_NVRAM_PPV_SLOT    (0) /* first nvram slot number */
#endif


/* @brief : Map PPM service info param to xtv bookable event */
static PPM_INT_STATUS MapServiceInformation(
                                PPM_API_SERVICE_INFO            *ppm_api_service_info,
                                DBP_CONTENT_ELEMENT             *xtv_bookable_event);

/* @brief : Map PPM dvb event info param to xtv bookable event */
static PPM_INT_STATUS MapDVBEventInformation(
                                PPM_API_DVB_EVENT_INFO          *ppm_api_dvb_event_info,
                                DBP_CONTENT_ELEMENT             *xtv_bookable_event);

/* @brief : Is PPM String param valid */
static bool IsValidPPMAPIString(PPM_API_STRING                 *ppm_string,
                                ULONG                       *length);

static void GetXTVServiceResolutionTypeFromPPMResolutionType(PPM_API_STREAM_DEFINITION_TYPE srv_type,
    DBP_STREAM_DEFINITION_TYPE* stream_type);

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
static void UpdateMediaInfo(PPM_INT_PARAMS *ppm_params,
    DBP_CONTENT_ELEMENT *update_content, LOCATOR *event_loc);
#endif

static void UpdateContentInstanceID(PPM_INT_PARAMS *ppm_params,
    DBP_CONTENT_ELEMENT *update_content, LOCATOR *event_loc);

static void UpdateSeriesInfo(PPM_INT_PARAMS *ppm_params,
    DBP_CONTENT_ELEMENT *update_content, LOCATOR *event_loc);

static void UpdateBookingType(PPM_ADD_REQUEST_PARAMS *add_param,
    DBP_CONTENT_ELEMENT *booking_info);

static PPM_INT_STATUS UpdateOPPVEventData(
                                    PPM_API_PURCHASE_INFO   *purchase_info,
                                    DBP_CONTENT_ELEMENT     *booking_info
                                   );

static PPM_INT_STATUS UpdateIPPVEventData(
                                    PPM_API_PURCHASE_INFO   *purchase_info,
                                    UBYTE                   *ca_service_data,
                                    PPM_API_BOOKING_TYPE    booking_type,
                                    DBP_CONTENT_ELEMENT     *booking_info
                                   );

static PPM_INT_STATUS UpdateCAServiceData(
                                    ULONG               acount_slot_id,
                                    ULONG               ca_service_id,
                                    UBYTE               *ca_service_data,
                                    DBP_CONTENT_ELEMENT *booking_info
                                   );

static PPM_INT_STATUS UpdatePPVEventGracePeriod(
                                        PPM_API_PPV_TYPE        ppv_type,
                                        PPM_API_BOOKING_TYPE    booking_type,
                                        DBP_CONTENT_ELEMENT     *booking_info
                                       );

static PPM_INT_STATUS MapCommonParams(PPM_INT_PARAMS *int_params,
    DBP_CONTENT_ELEMENT *booking_info);

#ifdef FEATURE_IP_PDL
static PPM_INT_STATUS MapIPEventInformation(PPM_API_IP_EVENT_INFO *ppm_api_ip_event_info,
                                                        DBP_CONTENT_ELEMENT *booking_info);
#endif
static void getBookingTypeFromUpdateRequest(PPM_INT_PARAMS *int_params,
    PPM_ADD_REQUEST_PARAMS *add_param);

/******************************************************************************
*  Function Name : PARAMMAP_2DPBookingParams
******************************************************************************/
/*!
*  \brief         Get DP booking info from PPM request params.
*
*  \param[in]     int_params   - PPM internal structure containing all params
*                                that are set for current request.
*  \param[out]     booking_info - Filtered params required only for booking.
*  \param[out]     locator - Returns locator from CU.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PARAMMAP_2DPBookingParams(
                                PPM_INT_PARAMS          *int_params,
                                DBP_CONTENT_ELEMENT     *booking_info,
                                LOCATOR *locator)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_OK;
    PPM_ADD_REQUEST_PARAMS *add_param = NULL;
    PPM_ADD_REQUEST_PARAMS update_request = {0};

    PPM_DECLARE_FUNCTION(("PARAMMAP_2DPBookingParams"));
    PPM_LOG_FN_ENTRY();

    do {
        if ((NULL == int_params) || (NULL == booking_info) || (NULL == locator))
        {
            PPM_LOG_ERROR(("NULL params"));
            ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((NULL == int_params->req_params.add) || (NULL == int_params->content_identifier))
        {
            PPM_LOG_ERROR(("Missing content identifier in PPM params"));
            ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Updating booking type based on PPM request */
        if (PPM_API_REQUEST_OPERATION_TYPE_ADD == int_params->request_type)
        {
            add_param = int_params->req_params.add;
        }
        else if (PPM_API_REQUEST_OPERATION_TYPE_UPDATE == int_params->request_type)
        {
            getBookingTypeFromUpdateRequest(int_params, &update_request);
            add_param = &update_request;
        }

        /* Map target type */
        switch (int_params->target_type)
        {
         case PPM_API_TARGET_TYPE_LOCAL_PVR:
             DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                         EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,
                                         CU_CONTENT_SOURCE_LOCAL,
                                         booking_info->num_of_properties);
            break;

         case PPM_API_TARGET_TYPE_NPVR:
            DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                        EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,
                                        CU_CONTENT_SOURCE_PPS,
                                        booking_info->num_of_properties);
            break;

         case PPM_API_TARGET_TYPE_HOMENETWORK_PVR:
             DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                         EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,
                                         CU_CONTENT_SOURCE_HN,
                                         booking_info->num_of_properties);
            break;

         /* Any has to be mapped to one of the above target type before reaching this point */
         case PPM_API_TARGET_TYPE_ANY:
         default:
            ppm_int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }

        if (PPM_INT_STATUS_OK != ppm_int_status)
        {
            PPM_LOG_ERROR(("Error mapping target type [%d]", int_params->target_type));
            break;
        }

        ppm_int_status = MapCommonParams(int_params, booking_info);

        /* Not mandatory */
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_DISK_QUOTA_ID,
            DBP_XQUOTA_ID_USER, booking_info->num_of_properties);

        UpdateBookingType(add_param, booking_info);

        ppm_int_status |=
            PARAMMAP_GetSourceLocatorFromCI(int_params->content_identifier, locator);

        DBP_UPDATE_PRIV_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_EVENT_REF,
                &locator->loc.evt_ref, sizeof(locator->loc.evt_ref), booking_info->num_of_properties);

        UpdateContentInstanceID(int_params, booking_info, locator);
        /* Not mandatory */
#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
        UpdateMediaInfo(int_params, booking_info, locator);
#endif

        UpdateSeriesInfo(int_params, booking_info, locator);

        /* TODO : MapTBRInformation YTI */

    } while (FALSE);

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}


PPM_INT_STATUS MapPurchaseInformation(
                                    PPM_API_PURCHASE_INFO   *purchase_info,
                                    UBYTE                   *ca_service_data,
                                    PPM_API_BOOKING_TYPE    booking_type,
                                    DBP_CONTENT_ELEMENT     *booking_info
                                   )
{
    PPM_INT_STATUS  ret_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("MapPurchaseInformation"));
    PPM_LOG_FN_ENTRY();

    if((PPM_API_PPV_TYPE_UNKNOWN != purchase_info->ppv_type) &&
       (PPM_API_PPV_TYPE_END != purchase_info->ppv_type)
      )
    {
        PPM_LOG_INFO(("ppv_type = %d", purchase_info->ppv_type));

        if((PPM_API_PPV_TYPE_OPPV == purchase_info->ppv_type) ||
           (PPM_API_PPV_TYPE_MOPPV == purchase_info->ppv_type)
          )
        {
            ret_status = UpdateOPPVEventData(purchase_info,
                                             booking_info
                                            );
        }
        else if((PPM_API_PPV_TYPE_IPPV == purchase_info->ppv_type) ||
                (PPM_API_PPV_TYPE_MIPPV == purchase_info->ppv_type)
               )
        {
            ret_status = UpdateIPPVEventData(purchase_info,
                                             ca_service_data,
                                             booking_type,
                                             booking_info
                                            );
        }
        else
        {
            PPM_LOG_ERROR(("Unknown/Unhandled ppv_type = %d passed",
                           purchase_info->ppv_type));
        }

        if((PPM_INT_STATUS_OK == ret_status) &&
           (purchase_info->purchase_slot_number < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS) &&
           (purchase_info->nvram_slot_number >= FIRST_NVRAM_PPV_SLOT) &&
           ((purchase_info->nvram_slot_number - FIRST_NVRAM_PPV_SLOT) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
          )
        {
            /** TODO: Persisting of booked programes in NVRAM is not supported.
             * If needed by project, need to implement the logic similar to
             * implemented in LPS_API_SetPurchaseHistoryInfo().
             */
            PPM_LOG_ERROR(("Purchase history needs to be implemented, not supported as of now"));
        }
    }
    else
    {
        PPM_LOG_ERROR(("Invalid ppv_type = %d passed", purchase_info->ppv_type));
    }

    PPM_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/* @brief : Get DVB Service/Event/IP locator from content identifier */
PPM_INT_STATUS PARAMMAP_GetSourceLocatorFromCI(
                                unsigned char *content_identifier,
                                LOCATOR *locator)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_DECLARE_FUNCTION(("PARAMMAP_GetSourceLocatorFromCI"));
    PPM_LOG_FN_ENTRY();

    if (OK ==
        LPS_API_UTIL_GetLocatorFromCU(content_identifier, locator))
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

PPM_INT_STATUS PARAMMAP_2DPGetProgIdFromContentIdentifier(
                unsigned char *content_identifier, ULONG *prog_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    LOCATOR locator = { 0 };

    PPM_DECLARE_FUNCTION(("PARAMMAP_2DPGetProgIdFromContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    if (OK ==
        LPS_API_UTIL_GetLocatorFromCU(content_identifier, &locator))
    {
        if (LOCATOR_TYPE_XTV_EVENT == locator.loc_type)
        {
            int_status = PPM_INT_STATUS_OK;
            *prog_id = locator.loc.xtv_prog_id;
        }
        else if ((LOCATOR_TYPE_DVB_EVENT == locator.loc_type) ||
            (LOCATOR_TYPE_DVB_REF_EVENT == locator.loc_type) ||
            (LOCATOR_TYPE_DVB_TS_EVENT == locator.loc_type) ||
            (LOCATOR_TYPE_IP_EVENT == locator.loc_type))
        {
            int_status = PPM_DP_GetProgIDFromDVBLocator(&locator, (uint32_t *)prog_id);
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}


/******************************************************************************
*  Function Name : PARAMMAP_GetUpdateBookingStrategyChangeParams
******************************************************************************/
/*!
*  \brief         Get UPDATE booking type / strategy change info from PPM
*                 request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    update_type   - Booking update type.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PARAMMAP_GetUpdateBookingStrategyChangeParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_UPDATE_TYPE    *update_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_UPDATE_REQUEST_PARAMS *update = NULL;

    PPM_DECLARE_FUNCTION(("PARAMMAP_GetUpdateBookingStrategyChangeParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == update_type)
        || (NULL == int_params->req_params.update)
        || (int_params->request_type != PPM_API_REQUEST_OPERATION_TYPE_UPDATE))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        update = int_params->req_params.update;

        *update_type = update->update_type;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}


static PPM_INT_STATUS UpdateOPPVEventData(
                                    PPM_API_PURCHASE_INFO   *purchase_info,
                                    DBP_CONTENT_ELEMENT     *booking_info
                                   )
{
    XBOOL   is_ca_viewed = XFALSE;
    ULONG   expiration_duration = 0U;

    PPM_DECLARE_FUNCTION(("UpdateOPPVEventData"));
    PPM_LOG_FN_ENTRY();

    DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV,
                                XTRUE,
                                booking_info->num_of_properties
                               );
    PPM_LOG_INFO(("OPPV:IS-OPPV = %d", XTRUE));

    if(0U == purchase_info->expiration_date)
    {
        expiration_duration = (CLIENT_GetDefaultPPVExpirationDuration() * 3600);
        PPM_LOG_INFO(("OPPV:Maximum Entitlement Date = %lu", expiration_duration));

        if(0U == expiration_duration)
        {
            DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                        EMD_PLANNER_PROP_MED,
                                        0U,
                                        booking_info->num_of_properties
                                       );
        }
        else
        {
            /** TODO: need to get eventStartTime and add it to expiration_duration
             * add set it with Data Provider. We need to check whether we can
             * use dvb_event_info->event_start_time as eventStartTime.
             */
        }
    }
    else
    {
        is_ca_viewed = ((purchase_info->viewed) ? (XTRUE) : (XFALSE));
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                    EMD_PLANNER_PROP_IS_CA_VIEWED,
                                    is_ca_viewed,
                                    booking_info->num_of_properties
                                   );
        PPM_LOG_INFO(("OPPV:CA-Viewed = %d", is_ca_viewed));

        DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property,
                                     EMD_PLANNER_PROP_PRICE,
                                     purchase_info->price_array.pString,
                                     purchase_info->price_array.string_len,
                                     booking_info->num_of_properties
                                    );
        PPM_LOG_INFO(("OPPV:Price = %s", purchase_info->price_array.pString));

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                    EMD_PLANNER_PROP_MED,
                                    purchase_info->expiration_date,
                                    booking_info->num_of_properties
                                   );
        PPM_LOG_INFO(("OPPV:Maximum Entitlement Date = %u", purchase_info->expiration_date));
    }

    /** TODO: When price string passed is NULL, need to set the price string
     * received from APIGetOPPVEventPriceInfo().
     */

    /** TODO: Grace Period correction property needs to be set. In legacy code
     * it is not set during booking. Only set Upon HandleXTVNotifications().
     */

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return PPM_INT_STATUS_OK;
}


static PPM_INT_STATUS UpdateIPPVEventData(
                                    PPM_API_PURCHASE_INFO   *purchase_info,
                                    UBYTE                   *ca_service_data,
                                    PPM_API_BOOKING_TYPE    booking_type,
                                    DBP_CONTENT_ELEMENT     *booking_info
                                   )
{
    XBOOL   is_ca_viewed = XFALSE;

    PPM_DECLARE_FUNCTION(("UpdateIPPVEventData"));
    PPM_LOG_FN_ENTRY();

    is_ca_viewed = ((purchase_info->viewed) ? (XTRUE) : (XFALSE));
    DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                EMD_PLANNER_PROP_IS_CA_VIEWED,
                                is_ca_viewed,
                                booking_info->num_of_properties
                               );
    PPM_LOG_INFO(("IPPV:CA-Viewed = %d", is_ca_viewed));

    DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property,
                                 EMD_PLANNER_PROP_PRICE,
                                 purchase_info->price_array.pString,
                                 purchase_info->price_array.string_len,
                                 booking_info->num_of_properties
                                );
    PPM_LOG_INFO(("IPPV:Price = %s", purchase_info->price_array.pString));

    if(INVALID_CARD_SLOT_NUMBER != purchase_info->purchase_slot_number)
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                    EMD_PLANNER_PROP_PURCHASE_TAG,
                                    purchase_info->purchase_slot_number,
                                    booking_info->num_of_properties
                                   );
        PPM_LOG_INFO(("IPPV:PurchaseTag = %u", purchase_info->purchase_slot_number));

        UpdateCAServiceData(purchase_info->purchase_slot_number,
                            purchase_info->ca_service_id,
                            ca_service_data,
                            booking_info
                           );
    }

    DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
                                XTRUE,
                                booking_info->num_of_properties
                               );
    PPM_LOG_INFO(("IPPV:IS-IPPV = %d", XTRUE));

    UpdatePPVEventGracePeriod(PPM_API_PPV_TYPE_IPPV,
                              booking_type,
                              booking_info
                             );

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return PPM_INT_STATUS_OK;
}


static PPM_INT_STATUS UpdateCAServiceData(
                                    ULONG               acount_slot_id,
                                    ULONG               ca_service_id,
                                    UBYTE               *ca_service_data,
                                    DBP_CONTENT_ELEMENT *booking_info
                                   )
{
    PPM_DECLARE_FUNCTION(("UpdateCAServiceData"));
    PPM_LOG_FN_ENTRY();

    ca_service_data[0] = IPPV_RECORD_HANDLE_DESCRIPTOR_TAG;
    ca_service_data[1] = IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH;

#ifndef CPU_BIG_ENDIAN
    /* ca service descriptor : ca slot number */
    ca_service_data[2] = (XUCHAR) ((acount_slot_id & 0x0000FF00UL) >> 8);
    ca_service_data[3] = (XUCHAR) (acount_slot_id & 0x000000FFUL);
    /* ca service descriptor : ca service id */
    ca_service_data[4] = (XUCHAR) ((ca_service_id & 0xFF000000UL) >> 24);
    ca_service_data[5] = (XUCHAR) ((ca_service_id & 0x00FF0000UL) >> 16);
    ca_service_data[6] = (XUCHAR) ((ca_service_id  & 0x0000FF00UL) >> 8);
    ca_service_data[7] = (XUCHAR) (ca_service_id  & 0x000000FFUL );
#else
    *((XUSHORT *)(ca_service_data + 2)) = (XUSHORT) acount_slot_id;
    *((XULONG *)(ca_service_data + 4)) = ca_service_id;
#endif

    DBP_UPDATE_PRIV_CONTENT_PROP(booking_info->content_property,
                                 EMD_PLANNER_PROP_CA_SERV_DATA,
                                 ca_service_data,
                                 CA_SERV_DATA_LENGTH,
                                 booking_info->num_of_properties
                                );

    DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                EMD_PLANNER_PROP_CA_SERV_DATA_LENGTH,
                                CA_SERV_DATA_LENGTH,
                                booking_info->num_of_properties
                               );

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return PPM_INT_STATUS_OK;
}


static PPM_INT_STATUS UpdatePPVEventGracePeriod(
                                        PPM_API_PPV_TYPE        ppv_type,
                                        PPM_API_BOOKING_TYPE    booking_type,
                                        DBP_CONTENT_ELEMENT     *booking_info
                                       )
{
    ULONG           ippv_grace_period = 0U;
    ULONG           oppv_grace_period = 0U;
    STATUS          int_status = ERROR;
    PPM_INT_STATUS  ret_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("UpdatePPVEventGracePeriod"));
    PPM_LOG_FN_ENTRY();

    int_status = CLIENT_GetGracePeriodDuration(&ippv_grace_period,
                                               &oppv_grace_period
                                              );
    if(OK == int_status)
    {
        if(PPM_API_PPV_TYPE_IPPV == ppv_type)
         {
            if((PPM_API_BOOKING_TYPE_DOWNLOAD == booking_type) ||
               (PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD == booking_type)
              )
            {
                ippv_grace_period = 0U;
            }

            DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                        EMD_PLANNER_PROP_GP_CORRECTION,
                                        ippv_grace_period,
                                        booking_info->num_of_properties
                                       );

            ret_status = PPM_INT_STATUS_OK;
            PPM_LOG_INFO(("IPPV: GracePeriod = %lu, booking_type = %u",
                          ippv_grace_period, booking_type));
         }
         else if(PPM_API_PPV_TYPE_OPPV == ppv_type)
         {
             DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                         EMD_PLANNER_PROP_GP_CORRECTION,
                                         oppv_grace_period,
                                         booking_info->num_of_properties
                                        );

             PPM_LOG_INFO(("OPPV: GracePeriod = %lu", oppv_grace_period));
             ret_status = PPM_INT_STATUS_OK;
         }
    }
    else
    {
        PPM_LOG_ERROR(("CLIENT_GetGracePeriodDuration failed, status = 0x%X",
                       int_status));
    }

    PPM_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static PPM_INT_STATUS MapCommonParams(PPM_INT_PARAMS *int_params,
    DBP_CONTENT_ELEMENT *booking_info)
{
    PPM_COMMON_REQUEST_PARAMS *common_param = NULL;
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("MapCommonParams"));
    PPM_LOG_FN_ENTRY();

    if (NULL == (common_param = int_params->common_params))
    {
        PPM_LOG_WARN(("MapCommonParams: NULL Common params"));

        PPM_LOG_FN_EXIT(ppm_int_status);
        return PPM_INT_STATUS_INVALID_PARAMETER;
    }

    /* Not mandatory */
    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY,
                                    common_param->booking_priority, booking_info->num_of_properties);
    }

    /* Not mandatory */
    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE,
                                    common_param->final_expiration_date, booking_info->num_of_properties);
    }

    /* Not mandatory */
    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_COPY_FLAG))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_COPY_STATUS,
                                    common_param->copy_flag, booking_info->num_of_properties);
    }

    /* Not mandatory */
    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_KEEP_OPTION))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_KEEP_FLAG,
                                    common_param->keep, booking_info->num_of_properties);
    }

    /* Not mandatory */
    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_IS_PROGRESSIVE_VIEW_ALLOWED,
                                    common_param->progressive_playback_option, booking_info->num_of_properties);
    }

    /* Not mandatory */
    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_IS_DELETE_ON_BOOTUP,
                                    common_param->auto_delete_option, booking_info->num_of_properties);
    }

    /* Not mandatory */
    if (NULL != common_param->dvb_event_info)
    {
        ppm_int_status |=
            MapDVBEventInformation(common_param->dvb_event_info,
                                   booking_info);

        /* Not mandatory */
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
            EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE, XTRUE, booking_info->num_of_properties);
    }

    /* Not mandatory */
    if (NULL != common_param->service_info)
    {
        ppm_int_status |=
            MapServiceInformation(common_param->service_info,
                                  booking_info);
    }

    /* Not mandatory */
    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_IS_AUTO_TUNE,
                                    common_param->is_autotune, booking_info->num_of_properties);
    }

    /** TODO: Parameters like common_param->aux_data required for HEP purchase,
     * TBR related parameters common_param->folder_id, common_param->collection_title
     * are not supported in PPM as of now. Needs implementation in later stages.
     */

#ifdef FEATURE_IP_PDL
    /* Not mandatory */
    if (NULL != common_param->ip_event_info)
    {
        ppm_int_status |=
            MapIPEventInformation(common_param->ip_event_info,booking_info);
    }
#endif

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
    }


#ifdef FEATURE_IP_PDL

/* @brief : Map PPM ip event info, LPS bookable ip event info   */
static PPM_INT_STATUS MapIPEventInformation(PPM_API_IP_EVENT_INFO *ppm_api_ip_event_info,
                                                        DBP_CONTENT_ELEMENT *booking_info)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t str_len = 0;

    PPM_DECLARE_FUNCTION(("MapIPEventInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != booking_info) && (NULL != ppm_api_ip_event_info))
    {
        /*
         * Update Number properties
         */
         DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_CONTENT_FLAG,
                            ppm_api_ip_event_info->event_content, booking_info->num_of_properties);

         DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_PARENTAL_RATING,
                            ppm_api_ip_event_info->event_rating, booking_info->num_of_properties);

         DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_GENRE,
                            ppm_api_ip_event_info->event_category, booking_info->num_of_properties);

         DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,
                            ppm_api_ip_event_info->asset_resolution_type, booking_info->num_of_properties);

         DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_DURATION,
                            ppm_api_ip_event_info->event_duration, booking_info->num_of_properties);

         DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_PROGRAM_SIZE_KB,
                            ppm_api_ip_event_info->event_estimated_size, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB,
                           ppm_api_ip_event_info->event_expected_size, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_CATCHUP_EVT_START_TIME,
                           ppm_api_ip_event_info->catchup_evt_start_time, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_GROUP_PROGRAMME_ID,
                           ppm_api_ip_event_info->group_program_id, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_IP_PROGRAM_ID,
                           ppm_api_ip_event_info->program_id, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_CATALOGUE_ID,
                           ppm_api_ip_event_info->catalog_id, booking_info->num_of_properties);

        /*
         * Update String properties
         */

        if (IsValidPPMAPIString(ppm_api_ip_event_info->event_synopsis, (ULONG*)&str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_SYNOPSIS,
                                         ppm_api_ip_event_info->event_synopsis->pString, str_len,
                                         booking_info->num_of_properties);
            str_len = 0;
        }

        str_len = EPGE_NV_MAX_EVENT_NAME_SIZE;
        if (IsValidPPMAPIString(ppm_api_ip_event_info->event_name, (ULONG*)&str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_TITLE,
                                         ppm_api_ip_event_info->event_name->pString, str_len,
                                         booking_info->num_of_properties);
            str_len = 0;
        }

        str_len = EPGE_MAX_CONTENT_URL_LEN;
        if (IsValidPPMAPIString(ppm_api_ip_event_info->oecm_url, (ULONG*)&str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_OECM_URL,
                                         ppm_api_ip_event_info->oecm_url->pString, str_len,
                                         booking_info->num_of_properties);
            str_len = 0;
        }

        str_len = EPGE_MAX_CONTENT_URL_LEN;
        if (IsValidPPMAPIString(ppm_api_ip_event_info->url, (ULONG*)&str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_CONTENT_SRC_URL,
                                         ppm_api_ip_event_info->url->pString, str_len,
                                         booking_info->num_of_properties);
            str_len = 0;
        }

        str_len = EPGE_MAX_ASSET_ID_LENGTH;
        if (IsValidPPMAPIString(ppm_api_ip_event_info->asset_id, (ULONG*)&str_len))
        {
            DBP_UPDATE_PRIV_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_XTV_S_ASSET_ID,
                                         ppm_api_ip_event_info->asset_id->pString, str_len,
                                         booking_info->num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                        EMD_PLANNER_PROP_XTV_S_ASSET_ID_LENGTH,
                                        str_len,
                                        booking_info->num_of_properties
                                       );
            str_len = 0;
        }

        str_len = EPGE_MAX_FECM_LENGTH;
        if (IsValidPPMAPIString(ppm_api_ip_event_info->fecm, (ULONG*)&str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_PURCHASE_PACKET,
                                         ppm_api_ip_event_info->fecm->pString, str_len,
                                         booking_info->num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
                                        EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID,
                                        XTRUE,
                                        booking_info->num_of_properties
                                       );
            str_len = 0;
        }

        str_len = EPGE_MAX_EPG_BIT_INFO_LENGTH;
        if (IsValidPPMAPIString(ppm_api_ip_event_info->epg_info_data, (ULONG*)&str_len))
        {
            DBP_UPDATE_PRIV_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_EPG_INFO_BITS,
                                         ppm_api_ip_event_info->epg_info_data->pString, str_len,
                                         booking_info->num_of_properties);
            str_len = 0;
        }

        str_len = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
        if (IsValidPPMAPIString(ppm_api_ip_event_info->ext_event_info, (ULONG*)&str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_EXTENDED_INFO,
                                         ppm_api_ip_event_info->ext_event_info->pString, str_len,
                                         booking_info->num_of_properties);
            str_len = 0;
        }

        ppm_int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}
#endif


/* @brief : Map PPM service info, LPS service info      */
static PPM_INT_STATUS MapServiceInformation(
                                PPM_API_SERVICE_INFO    *ppm_api_service_info,
                                DBP_CONTENT_ELEMENT     *content_element)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    ULONG str_len = 0;
    DBP_STREAM_DEFINITION_TYPE stream_type = DBP_STREAM_DEFINITION_TYPE_UNDEF;

    PPM_DECLARE_FUNCTION(("MapServiceInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_api_service_info) && (NULL != content_element))
    {
        DBP_UPDATE_INT_CONTENT_PROP(content_element->content_property, EMD_PLANNER_PROP_CHANNEL_NUMBER,
                                    ppm_api_service_info->channel_number, content_element->num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(content_element->content_property, EMD_PLANNER_PROP_SERVICE_TYPE,
                                    ppm_api_service_info->service_type, content_element->num_of_properties);

        GetXTVServiceResolutionTypeFromPPMResolutionType(ppm_api_service_info->resolution_type, &stream_type);
        DBP_UPDATE_INT_CONTENT_PROP(content_element->content_property, EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,
                                    stream_type, content_element->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_element->content_property, EMD_PLANNER_PROP_RADIO_SERVICE_TYPE,
                                    ppm_api_service_info->is_radio_service, content_element->num_of_properties);
        /* Radio type is not set */

        str_len = MAX_DVB_TITLE;
        if (IsValidPPMAPIString(ppm_api_service_info->service_name, &str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(content_element->content_property, EMD_PLANNER_PROP_CHANNEL_NAME,
                                         ppm_api_service_info->service_name->pString, str_len,
                                         content_element->num_of_properties);
            ppm_int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Map PPM DVB event info, LPS bookable event info     */
static PPM_INT_STATUS MapDVBEventInformation(
                                PPM_API_DVB_EVENT_INFO  *ppm_api_dvb_event_info,
                                DBP_CONTENT_ELEMENT     *xtv_bookable_event)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    ULONG str_len = 0;

    PPM_DECLARE_FUNCTION(("MapDVBEventInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_api_dvb_event_info) && (NULL != xtv_bookable_event))
    {
        str_len = EPGE_NV_MAX_EVENT_NAME_SIZE;
        if (IsValidPPMAPIString(ppm_api_dvb_event_info->event_name, &str_len))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_TITLE,
                                         ppm_api_dvb_event_info->event_name->pString, str_len,
                                         xtv_bookable_event->num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_DURATION,
                                        (ppm_api_dvb_event_info->event_duration * 1000), xtv_bookable_event->num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_PARENTAL_RATING,
                                        ppm_api_dvb_event_info->rating, xtv_bookable_event->num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_CONTENT_FLAG,
                                        ppm_api_dvb_event_info->content, xtv_bookable_event->num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_GENRE,
                                        ((ppm_api_dvb_event_info->genre & 0xF0)>>4)
                                        ,xtv_bookable_event->num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_SUBGENRE,
                                        (ppm_api_dvb_event_info->genre & 0x0F), xtv_bookable_event->num_of_properties);
            DBP_UPDATE_INT_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_EVENT_START_TIME,
                                        ppm_api_dvb_event_info->event_start_time, xtv_bookable_event->num_of_properties);

            str_len = SYNOPSIS_MAX_SIZE;
            /* Not mandatory */
            if (IsValidPPMAPIString(ppm_api_dvb_event_info->ext_event_desc, &str_len))
            {
                DBP_UPDATE_CHAR_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_SYNOPSIS,
                                             ppm_api_dvb_event_info->ext_event_desc->pString, str_len,
                                             xtv_bookable_event->num_of_properties);
            }

            str_len = EPGE_MAX_EPG_BIT_INFO_LENGTH;
            if (IsValidPPMAPIString(ppm_api_dvb_event_info->epg_info_data, &str_len))
            {
                DBP_UPDATE_PRIV_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_EPG_INFO_BITS,
                                             ppm_api_dvb_event_info->epg_info_data->pString, str_len,
                                             xtv_bookable_event->num_of_properties);
            }

            str_len = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;

            if (IsValidPPMAPIString(ppm_api_dvb_event_info->ext_event_info, &str_len))
            {
                DBP_UPDATE_CHAR_CONTENT_PROP(xtv_bookable_event->content_property, EMD_PLANNER_PROP_EXTENDED_INFO,
                                             ppm_api_dvb_event_info->ext_event_info->pString, str_len,
                                             xtv_bookable_event->num_of_properties);
            }

            ppm_int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Is PPM String param valid */
static bool IsValidPPMAPIString(PPM_API_STRING                 *ppm_string,
                                ULONG                       *length)
{
    bool ret = false;

    PPM_DECLARE_FUNCTION(("IsValidPPMAPIString"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_string) && (NULL != ppm_string->pString)
        && (ppm_string->string_len > 0))
    {
        if (ppm_string->string_len < *length)
        {
            *length = ppm_string->string_len;
        }
        ret = true;
    }

    return ret;
}

/* Below Function will get the XTV service Type from DBV service TYPE */
static void GetXTVServiceResolutionTypeFromPPMResolutionType(PPM_API_STREAM_DEFINITION_TYPE srv_type,
    DBP_STREAM_DEFINITION_TYPE *stream_type)
{
    switch(srv_type)
    {
    case PPM_API_STREAM_DEFINITION_TYPE_HD_VIDEO:
        *stream_type = DBP_STREAM_DEFINITION_TYPE_VIDEO_HD;
        break;
    case PPM_API_STREAM_DEFINITION_TYPE_3D_VIDEO:
        *stream_type = DBP_STREAM_DEFINITION_TYPE_VIDEO_3D;
        break;
    default:
        *stream_type = DBP_STREAM_DEFINITION_TYPE_VIDEO_SD;
        break;
    }
}


static void UpdateContentInstanceID(PPM_INT_PARAMS *ppm_params,
    DBP_CONTENT_ELEMENT *update_content, LOCATOR *event_loc)
{
    UBYTE id_buffer[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    USHORT contentID_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;

    if (NULL != ppm_params->common_params)
    {
        if ((NULL == ppm_params->common_params->content_id.pString) &&
            (OK == ENGAPIDvbEimGetContentID(event_loc, id_buffer, &contentID_len)) &&
            (contentID_len))
        {
            ppm_params->common_params->content_id.pString = (uint8_t *)PPM_Malloc(contentID_len);
            if (NULL != ppm_params->common_params->content_id.pString)
            {
                ppm_params->common_params->content_id.string_len = contentID_len;
                APIStrnCpy(ppm_params->common_params->content_id.pString, id_buffer, contentID_len);
                DBP_UPDATE_PRIV_CONTENT_PROP(update_content->content_property, EMD_PLANNER_PROP_CONTENTID,
                    ppm_params->common_params->content_id.pString, contentID_len, update_content->num_of_properties);
            }
            memset(id_buffer, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            contentID_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
        }

        if ((NULL == ppm_params->common_params->instance_id.pString) &&
            (OK == ENGAPIDvbEimGetInstanceID(event_loc, id_buffer, &contentID_len)) &&
            (contentID_len))
        {
            ppm_params->common_params->instance_id.pString = (uint8_t *)PPM_Malloc(contentID_len);
            if (NULL != ppm_params->common_params->instance_id.pString)
            {
                ppm_params->common_params->instance_id.string_len = contentID_len;
                APIStrnCpy(ppm_params->common_params->instance_id.pString, id_buffer, contentID_len);
                DBP_UPDATE_CHAR_CONTENT_PROP(update_content->content_property, EMD_PLANNER_PROP_INSTANCE_ID,
                    ppm_params->common_params->instance_id.pString, contentID_len, update_content->num_of_properties);
            }
        }
    }
}

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
static void UpdateMediaInfo(PPM_INT_PARAMS *ppm_params,
    DBP_CONTENT_ELEMENT *update_content, LOCATOR *event_loc)
{
#define MEDIA_OBJECT_LENGTH 1024
    UBYTE media[MEDIA_OBJECT_LENGTH];
    USHORT media_len = MEDIA_OBJECT_LENGTH;
    SYSTEM_STATUS  status = DP_API_STATUS_OK;

    PPM_DECLARE_FUNCTION(("UpdateMediaInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL != ppm_params->common_params)
    {
        /* Get Event Media information from EventDB and populate PVR DB
           Make sure only those media objects are added in PVR which is
           mentioned in configuration (TODO) */

        /* TODO: These function 'PVRDB_GetMediaObject' will get changed after Data Provider's DB module's refactoring. */

        if ((NULL == ppm_params->common_params->media_info.pString) &&
            (DP_API_STATUS_OK == PVRDB_GetMediaObject(media, &media_len, event_loc)) &&
            (media_len))
        {
            ppm_params->common_params->media_info.pString = (uint8_t *)PPM_Malloc(media_len);
            if (NULL != ppm_params->common_params->media_info.pString)
            {
                ppm_params->common_params->media_info.string_len = media_len;
                APIStrnCpy(ppm_params->common_params->media_info.pString, media, media_len);
                DBP_UPDATE_CHAR_CONTENT_PROP(update_content->content_property, EMD_PLANNER_PROP_INSTANCE_ID,
                    ppm_params->common_params->media_info.pString, media_len, update_content->num_of_properties);

                PPM_LOG_INFO(("UpdateMediaInfo: "
                    "event_media : %s, length : %d", media, media_len));
            }
            else
            {
                PPM_LOG_INFO(("UpdateMediaInfo: No Event Media Found"));
            }
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}
#endif

static void UpdateSeriesInfo(PPM_INT_PARAMS *ppm_params,
    DBP_CONTENT_ELEMENT *update_content, LOCATOR *event_loc)
{
    CRID_INFO crid_info = {0};
    ULONG ansi_exp_time = 0;
    NDS_TIME nds_time = {0};

    PPM_DECLARE_FUNCTION(("UpdateSeriesInfo"));
    PPM_LOG_FN_ENTRY();

    /* If the booking type is serie, then set series crid information to PVR DB*/
    if ((NULL != ppm_params->req_params.add) &&
        (PPM_API_BOOKING_TYPE_RECORD == ppm_params->req_params.add->booking_type) &&
        (PPM_API_BOOKING_STRATEGY_SCHEDULE == ppm_params->req_params.add->booking_strategy) &&
        (PPM_API_BOOKING_RECURRENCE_MULTIPLE == ppm_params->req_params.add->booking_recurrence))
    {
        if ((OK == APISchGetSeriesCridInfo(event_loc->loc.evt_ref, &crid_info)) &&
            (crid_info.series_id != INVALID_SERIES_ID))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property, EMD_PLANNER_PROP_CRID,
                                    crid_info.upid, update_content->num_of_properties);

            nds_time.mjd  = crid_info.upid_exp_date;
            nds_time.mutc = 0;
            APINdsTimeToAnsiTimeType(&nds_time, &ansi_exp_time);

            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property, EMD_PLANNER_PROP_CRID_EXP_DATE,
                                    ansi_exp_time, update_content->num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(update_content->content_property, EMD_PLANNER_PROP_SERIES_ID,
                                    crid_info.series_id, update_content->num_of_properties);

            PPM_LOG_INFO(("UpdateSeriesInfo: "
                "set series info series_id = %d",crid_info.series_id ));

        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

static void UpdateBookingType(PPM_ADD_REQUEST_PARAMS *add_param,
    DBP_CONTENT_ELEMENT *booking_info)
{
    ULONG xbooking_type = DBP_BOOKING_TYPE_EXPLICIT;
    PPM_API_BOOKING_TYPE ppm_booking_type = add_param->booking_type;

    PPM_DECLARE_FUNCTION(("UpdateSeriesInfo"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("booking_type %ld booking_recurrence %ld",
        add_param->booking_type, add_param->booking_recurrence));

    if (IS_PPM_BOOKING_TYPE_RECORD(ppm_booking_type)
            || IS_PPM_BOOKING_TYPE_REMOTE_RECORD(ppm_booking_type)
            || IS_PPM_BOOKING_TYPE_XPUSH(ppm_booking_type))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_STRATEGY_RECORD,
                                    TRUE, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_STRATEGY_REMIND,
                                    FALSE, booking_info->num_of_properties);
    }
    else if (IS_PPM_BOOKING_TYPE_REMIND(ppm_booking_type)
        || IS_PPM_BOOKING_TYPE_REMOTE_REMIND(ppm_booking_type))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_STRATEGY_REMIND,
                                    TRUE, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
            EMD_PLANNER_PROP_IS_REMINDER_SHOWN, FALSE, booking_info->num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_STRATEGY_RECORD,
                                    FALSE, booking_info->num_of_properties);
    }
    else if (IS_PPM_BOOKING_TYPE_DOWNLOAD(ppm_booking_type)
            || IS_PPM_BOOKING_TYPE_REMOTE_DOWNLOAD(ppm_booking_type))
    {
        DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                                    TRUE, booking_info->num_of_properties);
    }

    /* Updating booking type */
    if(IS_PPM_BOOKING_TYPE_REMOTE_RECORD(ppm_booking_type)
        || IS_PPM_BOOKING_TYPE_REMOTE_REMIND(ppm_booking_type)
        || IS_PPM_BOOKING_TYPE_REMOTE_DOWNLOAD(ppm_booking_type))
    {
        /* DBP_BOOKING_TYPE_REMBOOK is supported on XTV 1.4.9.5 stream onwards. */
        xbooking_type = DBP_BOOKING_TYPE_REMBOOK;
    }
    else if (IS_PPM_BOOKING_TYPE_TRANSCODE(ppm_booking_type))
    {
        xbooking_type = DBP_BOOKING_TYPE_TRANSCODE;
    }
    else if (IS_PPM_BOOKING_TYPE_XPUSH(ppm_booking_type))
    {
        xbooking_type = DBP_BOOKING_TYPE_PUSH;
    }

    if (PPM_API_BOOKING_RECURRENCE_MULTIPLE == add_param->booking_recurrence)
    {
        xbooking_type |= (DBP_BOOKING_TYPE_RECURRING | DBP_BOOKING_TYPE_SERIES);
    }

    DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property, EMD_PLANNER_PROP_BOOKING_TYPE, xbooking_type,
        booking_info->num_of_properties);

    DBP_UPDATE_INT_CONTENT_PROP(booking_info->content_property,
            EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED, TRUE, booking_info->num_of_properties);

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

static void getBookingTypeFromUpdateRequest(PPM_INT_PARAMS *int_params,
    PPM_ADD_REQUEST_PARAMS *add_param)
{
    switch(int_params->req_params.update->update_type)
    {
        case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES:
        case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES:
            add_param->booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
            add_param->booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            add_param->booking_type = PPM_API_BOOKING_TYPE_RECORD;
            break;
        case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND:
            add_param->booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            add_param->booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            add_param->booking_type = PPM_API_BOOKING_TYPE_REMIND;
            break;
        case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD:
            add_param->booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            add_param->booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            add_param->booking_type = PPM_API_BOOKING_TYPE_RECORD;
            break;
        default:
            break;
    }
}

