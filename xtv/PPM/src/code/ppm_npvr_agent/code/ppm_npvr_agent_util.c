/*****************************************************************************
 *  Copyright (c) 2013  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent_util.c
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM nPVR Agent Util functions implementation
 *
 ******************************************************************************/
/* Standard Includes */
#include <stdint.h>
#include <nds/xstd.h>

/* HDI Includes */
#include "type.h"
#include "device.h"

/* General Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API Includes */
#include "apippm.h"
#include "ppsc_api.h"
#include "locator.h"
#include "content_util.h"

#include "memcfg.h"
#include "dp_api.h"
#include "dp_db_planner.h"

#include "json_parser_util_api.h"
#include "pvr_parse_catalog_item_util.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_util.h"
#include "ppm_dp.h"
#include "ppm_npvr_agent.h"
#include "ppm_npvr_agent_util.h"

#define PPM_PPSC_NUM_CMDC_CONTENT_IDENTIFIERS           (2U)  /* Number of CMDC related Content identifiers to be set with PPSC for each request. */
#define PPM_PPSC_NUM_NON_CMDC_CONTENT_IDENTIFIERS       (1U)  /* Number of Non CMDC Content identifiers to be set with PPSC for each request. */
/* Number of milli seconds per second */
#define PPM_MILLISECS_PER_SEC                           (1000)

#define IS_VALID_PPM_BOOKING_PRIORITY(X) (0 != X)
#define IS_VALID_PPM_TIMEDATE(X) (0 != X)

#define CONVERT_BOOKINGPRIORITY_PPM_TO_PPSC(ppm_prio, ppsc_prio) (ppsc_prio = ppm_prio)
#define CONVERT_EXPIRY_DATE_TO_PPSC_AUTODELETE_DAYS(expiry_dtime, start_dtime) ((expiry_dtime - start_dtime) / SYSTEMTIME_SECS_IN_DAY)
#define CONVERT_LINK_EPISODE_TYPE_PPM_TO_PPSC(ppm_type, ppsc_type) (ppsc_type = ppm_type)
#define CONVERT_LINK_CHANNEL_TYPE_PPM_TO_PPSC(ppm_type, ppsc_type) (ppsc_type = ppm_type)

/*!
 *  @brief  This contains array of TMS event notifications object type strings
 */
char *g_ppm_npvr_agent_util_tms_en_object_type[PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_END] =
{
    "UNDEFINED",
    "LINEAR-RECORDING",
    "REMINDER",
    "VOD-ASSET",
    "PDL",
    "RECOMMENDATION",
    "PVR"
};

/*!
 *  @brief  This contains array of TMS event notifications event type strings
 */
char *g_ppm_npvr_agent_util_tms_en_event_type[PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_END] =
{
    "UNDEFINED",
    "ADDED",
    "DELETED",
    "UPDATED"
};

/*!
 *  @brief  This contains array of TMS event notifications update property strings
 */
char *g_ppm_npvr_agent_util_tms_en_properties[PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END] =
{
    "UNDEFINED",
    "state",
    "startTime",
    "duration",
    "recurrence",
    "startGuardTime",
    "endGuardTime",
    "priority",
    "autoDeleteDays",
    "recordingsToKeep",
    "linkEpisodeType",
    "linkChannelType",
    "isSynchronized",
    "keep",
    "lock",
    "playable",
    "bookingPending",
    "endAvailability",
    "assetExpiration"
    "isviewed"
};

/*!
 *  @brief  This contains array of TMS event notifications recurrence property strings
 */
char *g_ppm_npvr_agent_util_tms_en_property_recurrence[PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_END] =
{
    "UNDEFINED",
    "NONE",
    "SERIES",
    "SHOW",
    "DAILY",
    "WEEKLY",
    "WEEKDAY",
    "WEEKEND"
};

/*!
 *  @brief  This contains array of TMS event notifications link episode property strings
 */
char *g_ppm_npvr_agent_util_tms_en_property_link_episode[PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_END] =
{
    "UNDEFINED",
    "ANY",
    "NEW-EPISODES-ONLY"
};

/*!
 *  @brief  This contains array of TMS event notifications link chanel property strings
 */
char *g_ppm_npvr_agent_util_tms_en_property_link_channel[PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE_END] =
{
    "UNDEFINED",
    "ALL",
    "ORIGINAL"
};

/*!
 *  @brief  This contains array of TMS event notifications state property value strings
 */
char *g_ppm_npvr_agent_util_tms_en_property_state[PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_END] =
{
    "UNDEFINED",
    "BOOKED",
    "RECORDING",
    "RECORDED",
    "DOWNLOADING",
    "DOWNLOADED",
    "FAILED",
    "DELETED",
    "EXPIRED",
    "ACTIVE"
};

static void PPM_nPVRAgent_DestroyPPSCContentIDList(PPSC_API_REQUEST_PARAM *p_ppsc_req_param_list);

static PPM_INT_STATUS PPM_nPVRAgent_SetDvbTripletContentId(unsigned char *content_identifier,
                                                           PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id);

static PPM_INT_STATUS PPM_nPVRAgent_SetDvbQuadrupletContentId(unsigned char *content_identifier,
                                                              PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id);

static PPM_INT_STATUS PPM_nPVRAgent_SetPPSScheduleInstanceId(unsigned char *content_identifier,
                                                       PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id);

static PPM_INT_STATUS PPM_nPVRAgent_SetPPSURIContentId(unsigned char *content_identifier,
                                                       PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id);

static PPM_INT_STATUS PPM_nPVRAgent_DestroyPPSCReqParamtypes(uint32_t num_req_params,
                                                             PPSC_API_REQUEST_PARAM *p_ppsc_req_param_list);

static PPM_INT_STATUS PPM_nPVRAgent_CreatePPSCTitle(SYSTEMSTRING_Handle *title_sys_str,
                                                    PPM_API_STRING *p_title_str);

static PPM_INT_STATUS PPM_nPVRAgent_UpdatePPSCRecurrTypeFromTimeFreq(PPSC_API_BOOKING_RECURRENCE_TYPE *ppsc_recurr_type,
                                                                     PPM_API_TBR_FREQUENCY_TYPE tbr_freq_type);

static SYSTEM_STATUS PPM_nPVRAgent_FillEventNotifications(
                        uint8_t *           json,
                        uint32_t            json_length,
                        uint32_t *          ui_index,
                        void *              base_object,
                        uint32_t            object_index,
                        uint8_t *           key,
                        JSON_VALUE_TYPE     value_type,
                        void **             value,
                        bool *              skip_value);

static PPM_INT_STATUS PPM_nPVRAgent_PopulateEventNotifications(void  *event_msg1,
                                                               JSON_TMS_EVENT_NOTIFICATIONS *json_event_notification,
                                                               PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *event_notifications);

static PPM_INT_STATUS PPM_nPVRAgent_PopulateUpdateEventNotificationProperties(void *event_msg1,
                                                                              JSON_TMS_EVENT_NOTIFICATIONS *json_event_notification,
                                                                              PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *event_notifications);

static uint32_t PPM_nPVRAgent_ConvertStringToEnums(void *event_msg1,
                                                   JSON_STRING_OBJECT *str_obj,
                                                   char **str_array, uint32_t array_size);

static SYSTEMTIME_TIMEDATE PPM_nPVRAgent_ConvertTimeStringToSystemTime(void *event_msg1, JSON_STRING_OBJECT *str_obj);

static uint32_t PPM_nPVRAgent_ConvertDurationStringToInteger(void *event_msg1, JSON_STRING_OBJECT *duration_obj);

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_DestroyPPSCReqparams
*
******************************************************************************/
/*!
*  \brief         This function will Destroy PPSC request parameters internal
*                 resources.
*
*  \param[in]    p_ppsc_req_params - Reference to PPSC booking params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_DestroyPPSCReqparams(PPSC_API_REQUEST_PARAMETERS *p_ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_DestroyPPSCReqparams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != p_ppsc_req_params) &&
        (NULL != p_ppsc_req_params->request.booking_request))
    {
        int_status = PPM_INT_STATUS_OK;

        if ((PPSC_API_REQUEST_TYPE_ADD_BOOKING == p_ppsc_req_params->request_type) &&
            (NULL != p_ppsc_req_params->request.booking_request))
        {
            if (NULL != p_ppsc_req_params->request.booking_request->booking_params)
            {
                int_status = PPM_nPVRAgent_DestroyPPSCReqParamtypes(p_ppsc_req_params->request.booking_request->no_of_params,
                                                                    p_ppsc_req_params->request.booking_request->booking_params);

                PPM_FREE(p_ppsc_req_params->request.booking_request->booking_params);
            }
            PPM_FREE(p_ppsc_req_params->request.booking_request);
        }
        else if ((PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM == p_ppsc_req_params->request_type) &&
                 (NULL != p_ppsc_req_params->request.update_request))
        {
            if ((PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY== p_ppsc_req_params->request.update_request->update_type) &&
                (NULL != p_ppsc_req_params->request.update_request->update.update_prop))
            {
                if (NULL != p_ppsc_req_params->request.update_request->update.update_prop->update_param)
                {
                    int_status = PPM_nPVRAgent_DestroyPPSCReqParamtypes(p_ppsc_req_params->request.update_request->update.update_prop->num_params,
                                                                        p_ppsc_req_params->request.update_request->update.update_prop->update_param);

                    PPM_FREE(p_ppsc_req_params->request.update_request->update.update_prop->update_param);
                }

                PPM_FREE(p_ppsc_req_params->request.update_request->update.update_prop);
            }
            PPM_FREE(p_ppsc_req_params->request.update_request);
        }
        else if ((PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM == p_ppsc_req_params->request_type) &&
                 (NULL != p_ppsc_req_params->request.delete_request))
        {
            if (NULL != p_ppsc_req_params->request.delete_request->delete_params)
            {
                int_status = PPM_nPVRAgent_DestroyPPSCReqParamtypes(p_ppsc_req_params->request.delete_request->num_params,
                                                                    p_ppsc_req_params->request.delete_request->delete_params);

                PPM_FREE(p_ppsc_req_params->request.delete_request->delete_params);
            }
            PPM_FREE(p_ppsc_req_params->request.delete_request);
        }
        else if ((PPSC_API_REQUEST_TYPE_GET_PVRS == p_ppsc_req_params->request_type) &&
                 (NULL != p_ppsc_req_params->request.get_pvr_request))
        {
            if (NULL != p_ppsc_req_params->request.get_pvr_request->get_pvr_params)
            {
                int_status = PPM_nPVRAgent_DestroyPPSCReqParamtypes(p_ppsc_req_params->request.get_pvr_request->num_get_pvr_params,
                                                                    p_ppsc_req_params->request.get_pvr_request->get_pvr_params);
            }
        }
        else
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Invalid reeq type %d", p_ppsc_req_params->request_type));
        }
    }
    else
    {
        PPM_LOG_ERROR(("Invalid param req params 0x%x", p_ppsc_req_params));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_DestroyPPSCContentIDList
*
******************************************************************************/
/*!
*  \brief         This function will Destroy PPSC Content ID List
*
*  \param[in]     p_ppsc_req_param_list - Reference to PPSC request param list.
*
*  \return        None
*
******************************************************************************/
static void PPM_nPVRAgent_DestroyPPSCContentIDList(PPSC_API_REQUEST_PARAM *p_ppsc_req_param_list)
{
    uint32_t cont_id_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_DestroyPPSCContentIDList"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != p_ppsc_req_param_list) &&
        (NULL != p_ppsc_req_param_list->param.content_id_list))
    {
        if (NULL != p_ppsc_req_param_list->param.content_id_list->identifier_list)
        {
            for (cont_id_indx = 0U; cont_id_indx < p_ppsc_req_param_list->param.content_id_list->num_identifiers;cont_id_indx++)
            {
                if ((SYSTEMLOCATOR_NULL_HANDLE!= p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator) &&
                    (SYSTEMLOCATOR_ILLEGAL_HANDLE != p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator))
                {
                    SYSTEMLOCATOR_Delete(p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator);
                    p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
                }
            }
            PPM_FREE(p_ppsc_req_param_list->param.content_id_list->identifier_list);
         }
         PPM_FREE(p_ppsc_req_param_list->param.content_id_list);
     }

    PPM_LOG_FN_EXIT(0U);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_DestroyPPSCReqParamtypes
*
******************************************************************************/
/*!
*  \brief         This function will Destroy PPSC request parameters types
*
*  \param[in]     num_req_params - Number of request params.
*  \param[in]    p_ppsc_req_param_list - Reference to PPSC request param list.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_DestroyPPSCReqParamtypes(uint32_t num_req_params,PPSC_API_REQUEST_PARAM *p_ppsc_req_param_list)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    uint32_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_DestroyPPSCReqParamtypes"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U; l_indx < num_req_params;l_indx++)
    {
        if ((PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID == p_ppsc_req_param_list[l_indx].param_type) &&
            (NULL != p_ppsc_req_param_list[l_indx].param.content_id_list))
        {
            PPM_nPVRAgent_DestroyPPSCContentIDList(&p_ppsc_req_param_list[l_indx]);
        }
        else if ((PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE == p_ppsc_req_param_list[l_indx].param_type) &&
                 (SYSTEMSTRING_NULL_HANDLE != p_ppsc_req_param_list[l_indx].param.pvr_source))
        {
            SYSTEMSTRING_Destroy(p_ppsc_req_param_list[l_indx].param.pvr_source);
            p_ppsc_req_param_list[l_indx].param.pvr_source = SYSTEMSTRING_NULL_HANDLE;
        }
        else if ((PPSC_API_REQUEST_PARAM_TYPE_S_TITLE == p_ppsc_req_param_list[l_indx].param_type) &&
                 (SYSTEMSTRING_NULL_HANDLE != p_ppsc_req_param_list[l_indx].param.title))
        {
            SYSTEMSTRING_Destroy(p_ppsc_req_param_list[l_indx].param.title);
            p_ppsc_req_param_list[l_indx].param.title = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetDvbTripletContentId
*
******************************************************************************/
/*!
*  \brief         This function will extract DVB triplet out of content identifier
*                 and convert to PPSC content identifier format by creating system
*                 locator of the triplet.
*
*  \param[in]     content_identifier - Reference to Content identifier.
*  \param[out]    p_ppsc_content_id - Reference to PPSC content identifier.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_SetDvbTripletContentId(unsigned char *content_identifier,
                                                           PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_loc_status = SYSTEMLOCATOR_STATUS_FAILED;
    STATUS cu_status = NOT_OK;
    CU_SERVICE_REF  serv_ref;
    bool loop_out_condition = false;
    SYSTEMLOCATOR_Handle serv_sysloc_hdl = SYSTEMLOCATOR_NULL_HANDLE;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetDvbTripletContentId"));
    PPM_LOG_FN_ENTRY();

    do
    {
        cu_status = CU_GetContentReference(content_identifier, CU_GET_REF_TYPE_SERVICE_REF,
                                           (void *)&serv_ref, sizeof(CU_SERVICE_REF));


        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to get content reference cu_status 0x%x", cu_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB,
                                                   SYSTEMLOCATOR_TYPE_SERVICE, &serv_sysloc_hdl);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to create system locator status - 0x%x", sys_loc_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetIntegerProperty(serv_sysloc_hdl, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                          (uint32_t)serv_ref.original_network_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set Nw id prop status - 0x%x", sys_loc_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetIntegerProperty(serv_sysloc_hdl, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                          (uint32_t)serv_ref.transport_stream_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set ts id prop status - 0x%x", sys_loc_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetIntegerProperty(serv_sysloc_hdl, SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                          (uint32_t)serv_ref.service_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set serv id prop status - 0x%x", sys_loc_status));
            break;
        }

        p_ppsc_content_id->identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_SERVICE_REF;
        p_ppsc_content_id->identifier.locator = serv_sysloc_hdl;
        int_status = PPM_INT_STATUS_OK;
    } while (loop_out_condition);

    if ((PPM_INT_STATUS_OK != int_status) &&
        ((SYSTEMLOCATOR_NULL_HANDLE != serv_sysloc_hdl) &&
         (SYSTEMLOCATOR_ILLEGAL_HANDLE != serv_sysloc_hdl)))
    {
        (void)SYSTEMLOCATOR_Delete(serv_sysloc_hdl);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetDvbQuadrupletContentId
*
******************************************************************************/
/*!
*  \brief         This function will extract DVB Quadruplet out of content identifier
*                 and convert to PPSC content identifier format by creating system
*                 locator of the Quadruplet.
*
*  \param[in]     content_identifier - Reference to Content identifier.
*  \param[out]    p_ppsc_content_id - Reference to PPSC content identifier.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_SetDvbQuadrupletContentId(unsigned char *content_identifier,
                                                              PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_loc_status = SYSTEMLOCATOR_STATUS_FAILED;
    STATUS cu_status = NOT_OK;
    CU_DVB_EVENT_REF event_ref;
    bool loop_out_condition = false;
    SYSTEMLOCATOR_Handle event_sysloc_hdl = SYSTEMLOCATOR_NULL_HANDLE;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetDvbQuadrupletContentId"));
    PPM_LOG_FN_ENTRY();

    do
    {
        cu_status = CU_GetContentReference(content_identifier, CU_GET_REF_TYPE_EVENT_REF,
                                           (void *)&event_ref, sizeof(CU_DVB_EVENT_REF));


        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to get content reference cu_status 0x%x", cu_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB,
                                                   SYSTEMLOCATOR_TYPE_PROGRAMME, &event_sysloc_hdl);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetIntegerProperty(event_sysloc_hdl, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                          (uint32_t)event_ref.original_network_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set Nw id prop status - 0x%x", sys_loc_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetIntegerProperty(event_sysloc_hdl, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                          (uint32_t)event_ref.transport_stream_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set ts id prop status - 0x%x", sys_loc_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetIntegerProperty(event_sysloc_hdl, SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                          (uint32_t)event_ref.service_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set serv id prop status - 0x%x", sys_loc_status));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetIntegerProperty(event_sysloc_hdl, SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                                                          (uint32_t)event_ref.event_id);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set event id prop status - 0x%x", sys_loc_status));
            break;
        }

        p_ppsc_content_id->identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_EVENT_REF;
        p_ppsc_content_id->identifier.locator = event_sysloc_hdl;
        int_status = PPM_INT_STATUS_OK;
    } while (loop_out_condition);

    if ((PPM_INT_STATUS_OK != int_status) &&
        ((SYSTEMLOCATOR_NULL_HANDLE != event_sysloc_hdl) &&
         (SYSTEMLOCATOR_ILLEGAL_HANDLE != event_sysloc_hdl)))
    {
        (void)SYSTEMLOCATOR_Delete(event_sysloc_hdl);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetPPSScheduleInstanceId
*
******************************************************************************/
/*!
*  \brief         This function will extract content id and content instance id
*                 out of content identifier and convert to PPSC content identifier
*                 format by creating system locators of the ids.
*
*  \param[in]     content_identifier - Reference to Content identifier.
*  \param[out]    p_ppsc_content_id - Reference to PPSC content identifier.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_SetPPSScheduleInstanceId(unsigned char *content_identifier,
                                                             PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle sch_sysloc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle sch_inst_sysloc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS sys_loc_status = SYSTEMLOCATOR_STATUS_FAILED;
    unsigned char *cmdc_content_id_str = NULL;
    unsigned char *cmdc_content_instid_str = NULL;
    STATUS cu_status = NOT_OK;
    bool loop_out_condition = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetPPSScheduleInstanceId"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == p_ppsc_content_id)
        {
            PPM_LOG_ERROR(("Invalid PPSC content id"));
            break;
        }

        p_ppsc_content_id[0].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_START;
        p_ppsc_content_id[1].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_START;

        p_ppsc_content_id[0].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
        p_ppsc_content_id[1].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;

        cmdc_content_id_str = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (NULL == cmdc_content_id_str)
        {
            PPM_LOG_ERROR(("Failed to alloc mem for content id string"));
            break;
        }

        cu_status = CU_GetContentReference(content_identifier, CU_GET_REF_TYPE_CONTENT_ID,
                                           (void *)cmdc_content_id_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to get CU content id ref"));
            break;
        }

        cmdc_content_instid_str = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (NULL == cmdc_content_instid_str)
        {
            PPM_LOG_ERROR(("Failed to alloc mem for inst id string"));
            break;
        }

        cu_status = CU_GetContentReference(content_identifier, CU_GET_REF_TYPE_CONTENT_INST_ID,
                                           (void *)cmdc_content_instid_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to get CU inst id ref"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                   SYSTEMLOCATOR_TYPE_GENERIC_ID, &sch_sysloc_hdl);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to create content id sys loc"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetStringProperty(sch_sysloc_hdl,
                                                         SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                         cmdc_content_id_str);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set content id sys locator prop"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                   SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                                   &sch_inst_sysloc_hdl);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to create inst id sys loc"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetStringProperty(sch_inst_sysloc_hdl,
                                                         SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                         cmdc_content_instid_str);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set inst id sys locator prop"));
            break;
        }

        p_ppsc_content_id[0].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_CONTENT_ID;
        p_ppsc_content_id[0].identifier.locator = sch_sysloc_hdl;

        p_ppsc_content_id[1].identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_INSTANCE_ID;
        p_ppsc_content_id[1].identifier.locator = sch_inst_sysloc_hdl;

        int_status = PPM_INT_STATUS_OK;
    } while (loop_out_condition);

    PPM_SAFE_FREE(cmdc_content_id_str);
    PPM_SAFE_FREE(cmdc_content_instid_str);

    if (PPM_INT_STATUS_OK != int_status)
    {
        if ((SYSTEMLOCATOR_NULL_HANDLE != sch_sysloc_hdl) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != sch_sysloc_hdl))
        {
            (void)SYSTEMLOCATOR_Delete(sch_sysloc_hdl);
        }

        if ((SYSTEMLOCATOR_NULL_HANDLE != sch_inst_sysloc_hdl) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != sch_inst_sysloc_hdl))
        {
            (void)SYSTEMLOCATOR_Delete(sch_inst_sysloc_hdl);
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetPPSScheduleInstanceId
*
******************************************************************************/
/*!
*  \brief         This function will extract Content URI out of content identifier
*                 and convert to PPSC content identifier format by creating system
*                 locator of it.
*
*  \param[in]     content_identifier - Reference to Content identifier.
*  \param[out]    p_ppsc_content_id - Reference to PPSC content identifier.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_SetPPSURIContentId(unsigned char *content_identifier,
                                                       PPSC_API_CONTENT_IDENTIFIER *p_ppsc_content_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle uri_sysloc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS sys_loc_status = SYSTEMLOCATOR_STATUS_FAILED;
    unsigned char *uri_content_id_str = NULL;
    STATUS cu_status = NOT_OK;
    bool loop_out_condition = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetPPSURIContentId"));
    PPM_LOG_FN_ENTRY();

    do
    {
        p_ppsc_content_id->identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;

        uri_content_id_str = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (NULL == uri_content_id_str)
        {
            PPM_LOG_ERROR(("Failed to alloc mem for content idenfifier"));
            break;
        }

        /* TODO CU to expose URI reference type and query using that type. */
        cu_status = CU_GetContentReference(content_identifier, CU_GET_REF_TYPE_PVR_ITEM_URI,
                                           (void *)uri_content_id_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to get CU content id ref"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                   SYSTEMLOCATOR_TYPE_GENERIC_ID, &uri_sysloc_hdl);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to create sys loc"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetStringProperty(uri_sysloc_hdl,
                                                         SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                         uri_content_id_str);

        if(SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            PPM_LOG_ERROR(("Failed to set sys loc prop"));
            break;
        }

        p_ppsc_content_id->identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI;
        p_ppsc_content_id->identifier.locator = uri_sysloc_hdl;
        int_status = PPM_INT_STATUS_OK;
    } while (loop_out_condition);

    PPM_SAFE_FREE(uri_content_id_str);

    if ((PPM_INT_STATUS_OK != int_status) &&
        ((SYSTEMLOCATOR_NULL_HANDLE != uri_sysloc_hdl) &&
         (SYSTEMLOCATOR_ILLEGAL_HANDLE != uri_sysloc_hdl)))
    {
        (void)SYSTEMLOCATOR_Delete(uri_sysloc_hdl);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetPPSContentIdentifierList
*
******************************************************************************/
/*!
*  \brief         This function will set PPSC content identifier list by converting
*                 content identifier
*
*  \param[in]     content_identifier - Reference to Content identifier.
*  \param[out]    p_request_param - Reference to PPSC request param.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_SetPPSContentIdentifierList(unsigned char *content_identifier,
                                                         PPSC_API_REQUEST_PARAM *p_request_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    CU_CONTENT_SOURCE identifier_src = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    PPSC_API_CONTENT_IDENTIFIER *p_content_id = NULL;
    PPSC_API_CONTENT_IDENTIFIER_LIST *p_content_ident_list = NULL;
    STATUS cu_status = NOT_OK;
    bool loop_out_condition = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetPPSContentIdentifierList"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == content_identifier)
        {
            PPM_LOG_ERROR(("Invalid content idenfifier"));
            break;
        }

        if (NULL == p_request_param)
        {
            PPM_LOG_ERROR(("Invalid Request param"));
            break;
        }

        cu_status = CU_GetContentSource(content_identifier, &identifier_src);

        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to get CU content source"));
            break;
        }

        cu_status = CU_GetContentType(content_identifier, &content_type);

        if (OK != cu_status)
        {
            PPM_LOG_ERROR(("Failed to get CU content type"));
            break;
        }

        if (CU_CONTENT_SOURCE_CMDC == identifier_src)
        {
            p_content_id = (PPSC_API_CONTENT_IDENTIFIER *)PPM_Malloc((sizeof(PPSC_API_CONTENT_IDENTIFIER))*2);
        }
        else
        {
            p_content_id = (PPSC_API_CONTENT_IDENTIFIER *)PPM_Malloc(sizeof(PPSC_API_CONTENT_IDENTIFIER));
        }

        if (NULL == p_content_id)
        {
            PPM_LOG_ERROR(("Failed to alloc mem for PPSC content identifier"));
            break;
        }

        p_content_ident_list = (PPSC_API_CONTENT_IDENTIFIER_LIST *)PPM_Malloc(sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST));

        if (NULL == p_content_ident_list)
        {
            PPM_LOG_ERROR(("Failed to alloc mem for PPSC content identifier list"));
            break;
        }

        PPM_LOG_INFO(("content src %u content type %u", identifier_src, content_type));

        if (CU_CONTENT_TYPE_SERVICE == content_type)
        {
            int_status = PPM_nPVRAgent_SetDvbTripletContentId(content_identifier,
                                                                 p_content_id);
        }
        else if (CU_CONTENT_TYPE_LINEAR == content_type)
        {
            if (CU_CONTENT_SOURCE_LOCAL == identifier_src)
            {
                int_status = PPM_nPVRAgent_SetDvbQuadrupletContentId(content_identifier,
                                                                  p_content_id);
            }
            else if ((CU_CONTENT_SOURCE_PPS == identifier_src) ||
                        (CU_CONTENT_SOURCE_CMDC == identifier_src))
            {
                int_status = PPM_nPVRAgent_SetPPSScheduleInstanceId(content_identifier,
                                                                    p_content_id);
            }
        }
        else if (CU_CONTENT_TYPE_PVR == content_type)
        {
            if ((CU_CONTENT_SOURCE_PPS == identifier_src) ||
                    (CU_CONTENT_SOURCE_CMDC == identifier_src))
            {
                int_status = PPM_nPVRAgent_SetPPSURIContentId(content_identifier,
                                                              p_content_id);
            }
            else
            {
                PPM_LOG_ERROR(("Source can't be local for PVR content "));
            }
        }
    } while (loop_out_condition);

    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_SAFE_FREE(p_content_id);
        PPM_SAFE_FREE(p_content_ident_list);
    }
    else if ((NULL != p_content_ident_list) &&
             (NULL != p_request_param))
    {
        if ((CU_CONTENT_SOURCE_CMDC == identifier_src) &&
            (CU_CONTENT_TYPE_LINEAR == content_type))
        {
            p_content_ident_list->num_identifiers = PPM_PPSC_NUM_CMDC_CONTENT_IDENTIFIERS;
        }
        else
        {
            p_content_ident_list->num_identifiers = PPM_PPSC_NUM_NON_CMDC_CONTENT_IDENTIFIERS;
        }
        p_content_ident_list->identifier_list = p_content_id;
        p_request_param->param.content_id_list = p_content_ident_list;
        p_request_param->param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetPPSCParamsFromCommonParams
*
******************************************************************************/
/*!
*  \brief         This function will set PPSC request params from PPM internal
*                 common params and returns the number of the params been set.
*
*  \param[in]    p_int_params - Reference to PPM internal params.
*  \param[out]     p_req_param - Reference to PPSC request params.
*
*  \return        uint32_t - Number of updated PPSC request params.
*
******************************************************************************/
uint32_t PPM_nPVRAgent_SetPPSCParamsFromCommonParams(PPM_INT_PARAMS *p_int_params,
                                                     PPSC_API_REQUEST_PARAM *p_req_param)
{
    PPM_COMMON_REQUEST_PARAMS *p_common_params = NULL;
    uint32_t pps_param_count = 0U;
    SYSTEMTIME_TIMEDATE systemtime = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetPPSCParamsFromCommonParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != p_int_params) &&
        (NULL != p_int_params->common_params))
    {
        p_common_params = p_int_params->common_params;

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                            PPM_API_PARAMETER_TYPE_LOCK_OPTION))
        {
            p_req_param[pps_param_count].param.lock = p_common_params->lock;
            p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_LOCK;
            pps_param_count++;
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                            PPM_API_PARAMETER_TYPE_KEEP_OPTION))
        {
            p_req_param[pps_param_count].param.keep = p_common_params->keep;
            p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_KEEP;
            pps_param_count++;
        }

        /* conflict check if applicable only if request is of type ADD OR request
           is of type UPDATE and there is a booking type update i,e strategy change.
           Conflict on booking strategy change is not considered here. Update below
           condition in future to enable conflict check for UPDATE request. */
        if (PPM_API_REQUEST_OPERATION_TYPE_ADD == p_int_params->request_type)
        {
            if (PPM_PMASK_CHECK(p_int_params->pmask,
                                PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT))
            {
                /* ignore conflict param is set by ppm client */
                p_req_param[pps_param_count].param.ignore_conflicts = p_common_params->ignore_conflict;
                p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_IGNORE_CONFLICTS;
                pps_param_count++;
            }
            else
            {
                /* ignore conflict param is not set, by default set to false, that is */
                /* check conflict always.                                             */
                p_req_param[pps_param_count].param.ignore_conflicts = false;
                p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_IGNORE_CONFLICTS;
                pps_param_count++;
            }
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                            PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION))
        {
            p_req_param[pps_param_count].param.last_viewed_position = p_common_params->last_viewed_position;
            p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_LAST_VIEWED_POSITION;
            pps_param_count++;
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                            PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY))
        {
            if (IS_VALID_PPM_BOOKING_PRIORITY(p_int_params->common_params->booking_priority))
            {
                CONVERT_BOOKINGPRIORITY_PPM_TO_PPSC(p_int_params->common_params->booking_priority,
                    p_req_param[pps_param_count].param.booking_priority);

                p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_PRIORITY;
                pps_param_count++;
            }
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                            PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE))
        {
            /* Getting UTC current time */
            if (SYSTEM_STATUS_OK == SYSTEMTIME_GetTime(&systemtime))
            {
                /* Checking proper expiry time given */
                if (IS_VALID_PPM_TIMEDATE(p_int_params->common_params->final_expiration_date) &&
                    (systemtime < p_int_params->common_params->final_expiration_date))
                {
                    p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_AUTO_DELETE_DAYS;

                    p_req_param[pps_param_count].param.auto_delete_days = CONVERT_EXPIRY_DATE_TO_PPSC_AUTODELETE_DAYS(
                        p_int_params->common_params->final_expiration_date, systemtime);

                    pps_param_count++;
                }
            }
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                            PPM_API_PARAMETER_TYPE_COLLECTION_TITLE))
        {
            if (NULL != p_int_params->common_params->collection_title.pString)
            {
                p_req_param[pps_param_count].param.title = SYSTEMSTRING_NULL_HANDLE;
                if (SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_Create(p_int_params->common_params->collection_title.pString,
                                                p_int_params->common_params->collection_title.string_len,
                                                SYSTEMSTRING_ENCODING_UTF8, SYSTEMLANG_ANY, true,
                                                &(p_req_param[pps_param_count].param.title)))
                {
                    p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_TITLE;
                    pps_param_count++;
                }
                else
                {
                    PPM_LOG_ERROR(("Failed to create title src sys string"));
                }
            }
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                    PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION))
        {
            if (NULL != p_int_params->common_params->dvb_event_info)
            {
                p_req_param[pps_param_count].param.event_start_time = p_int_params->common_params->dvb_event_info->event_start_time;
                p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_EVENT_START_TIME;
                pps_param_count++;
            }
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                    PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS))
        {
            if (0 != p_int_params->common_params->max_collection_events)
            {
                p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_NUM_RECORDINGS_TO_KEEP;
                p_req_param[pps_param_count].param.recordings_to_keep = p_int_params->common_params->max_collection_events;
                pps_param_count++;
            }
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                    PPM_API_PARAMETER_TYPE_LINK_EPISODE_TYPE))
        {
            p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_LINK_EPISODE_TYPE;
            CONVERT_LINK_EPISODE_TYPE_PPM_TO_PPSC(p_int_params->common_params->link_episode_type, p_req_param[pps_param_count].param.link_episode_type);
            pps_param_count++;
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                    PPM_API_PARAMETER_TYPE_LINK_CHANNEL_TYPE))
        {
            p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_LINK_CHANNEL_TYPE;
            CONVERT_LINK_EPISODE_TYPE_PPM_TO_PPSC(p_int_params->common_params->link_channel_type, p_req_param[pps_param_count].param.link_channel_type);
            pps_param_count++;
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                    PPM_API_PARAMETER_TYPE_START_GUARD_TIME))
        {
            p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_GUARD_TIME;
            p_req_param[pps_param_count].param.start_guard_time = p_int_params->common_params->start_guard_time;
            pps_param_count++;
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                    PPM_API_PARAMETER_TYPE_END_GUARD_TIME))
        {
            p_req_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_GUARD_TIME;
            p_req_param[pps_param_count].param.end_guard_time = p_int_params->common_params->end_guard_time;
            pps_param_count++;
        }

        if (PPM_PMASK_CHECK(p_int_params->pmask,
                    PPM_API_PARAMETER_TYPE_USER_PROFILE_ID))
        {
            /* Needs to check possible values and has to do conversion from PPM to PPSS-C API params */
        }
    }
    else
    {
        PPM_LOG_ERROR(("Invalid param - 0x%x", p_int_params));
    }

    PPM_LOG_FN_EXIT(pps_param_count);
    return pps_param_count;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetPPSCParamsFromTBRInfo
*
******************************************************************************/
/*!
*  \brief         This function will set PPSC request params from PPM Time
*                 based recording params.
*
*  \param[in]    p_add_params - Reference to PPM ADD params.
*  \param[out]     p_req_param - Reference to PPSC request params.
*
*  \return        uint32_t - Number of updated PPSC request params.
*
******************************************************************************/
uint32_t PPM_nPVRAgent_SetPPSCParamsFromTBRInfo(PPM_ADD_REQUEST_PARAMS *p_add_params,
                                                PPSC_API_REQUEST_PARAM *p_request_param)
{
    SYSTEMSTRING_Handle title_sys_str = SYSTEMSTRING_NULL_HANDLE;
    uint32_t pps_param_count = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetPPSCParamsFromTBRInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != p_add_params) &&
        (NULL != p_add_params->tbr_info))
    {
        if ((PPM_API_INVALID_VALUE != p_add_params->tbr_info->start_date_time) &&
            (p_add_params->tbr_info->duration))
        {
            p_request_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_TIME;
            p_request_param[pps_param_count].param.start_time = p_add_params->tbr_info->start_date_time;
            pps_param_count++;

            p_request_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_TIME;
            p_request_param[pps_param_count].param.end_time = p_add_params->tbr_info->start_date_time +
                                                    (p_add_params->tbr_info->duration / PPM_MILLISECS_PER_SEC);
            pps_param_count++;

			if (0 != p_add_params->tbr_info->max_recorded_events)
			{
            	p_request_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_NUM_RECORDINGS_TO_KEEP;
            	p_request_param[pps_param_count].param.recordings_to_keep = p_add_params->tbr_info->max_recorded_events;
            	pps_param_count++;
			}

            /* Checking proper expiry time given */
            if (IS_VALID_PPM_TIMEDATE(p_add_params->tbr_info->expiry_date_time) &&
                (p_add_params->tbr_info->expiry_date_time > p_add_params->tbr_info->start_date_time))
            {
                p_request_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_AUTO_DELETE_DAYS;

                p_request_param[pps_param_count].param.auto_delete_days = CONVERT_EXPIRY_DATE_TO_PPSC_AUTODELETE_DAYS(
                    p_add_params->tbr_info->expiry_date_time, p_add_params->tbr_info->start_date_time);

                pps_param_count++;
            }

            if ((NULL != p_add_params->tbr_info->title) &&
                (NULL != p_add_params->tbr_info->title->pString) &&
                (p_add_params->tbr_info->title->string_len) &&
                (PPM_INT_STATUS_OK == PPM_nPVRAgent_CreatePPSCTitle(&title_sys_str, p_add_params->tbr_info->title)))
            {
                p_request_param[pps_param_count].param.title = title_sys_str;
                p_request_param[pps_param_count].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_TITLE;
                pps_param_count++;
            }
        }
    }

    PPM_LOG_FN_EXIT(pps_param_count);
    return pps_param_count;
}


/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetPPSRecurrenceType
*
******************************************************************************/
/*!
*  \brief         This function will set PPSC recurrence type from PPM internal params.
*
*  \param[out]    title_sys_str - Reference to system string handle.
*  \param[in]     p_title_str - Reference to title plain string.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_SetPPSRecurrenceType(PPM_INT_PARAMS *p_int_params,
                                                     PPSC_API_REQUEST_PARAM *p_req_param)
{
        PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

        if ((NULL != p_int_params) &&  (NULL != p_req_param))
        {
            p_req_param->param_type = PPSC_API_REQUEST_PARAM_TYPE_I_RECURRENCE;
            p_req_param->param.recurrence_type = PPSC_API_BOOKING_RECURRENCE_TYPE_ONCE;
            int_status = PPM_INT_STATUS_OK;

            if ((PPM_API_REQUEST_OPERATION_TYPE_ADD == p_int_params->request_type) &&
                (NULL != p_int_params->req_params.add) &&
                (PPM_API_BOOKING_RECURRENCE_MULTIPLE == p_int_params->req_params.add->booking_recurrence))
            {
                if (PPM_API_BOOKING_STRATEGY_SCHEDULE == p_int_params->req_params.add->booking_strategy)
                {
                    p_req_param->param.recurrence_type = PPSC_API_BOOKING_RECURRENCE_TYPE_SERIES;
                }
                else if (PPM_API_BOOKING_STRATEGY_TIMEBASE == p_int_params->req_params.add->booking_strategy)
                {
                    p_req_param->param.recurrence_type = PPSC_API_BOOKING_RECURRENCE_TYPE_DAILY;
                    if ((NULL != p_int_params->req_params.add->tbr_info))
                    {
                        int_status = PPM_nPVRAgent_UpdatePPSCRecurrTypeFromTimeFreq(&p_req_param->param.recurrence_type,
                                            p_int_params->req_params.add->tbr_info->time_freq_info.time_frequency_type);
                    }
                }
            }
        }

        return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_CreatePPSCTitle
*
******************************************************************************/
/*!
*  \brief         This function will create System string for provided title plain
*                 string.
*
*  \param[out]    title_sys_str - Reference to system string handle.
*  \param[in]     p_title_str - Reference to title plain string.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_CreatePPSCTitle(SYSTEMSTRING_Handle *title_sys_str,
                                             PPM_API_STRING *p_title_str)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_CreatePPSCTitle"));
    PPM_LOG_FN_ENTRY();

    *title_sys_str = SYSTEMSTRING_NULL_HANDLE;
    if (SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_Create(p_title_str->pString, p_title_str->string_len,
                                                      SYSTEMSTRING_ENCODING_UTF8,
                                                      SYSTEMLANG_ANY,
                                                      true,
                                                      title_sys_str))
    {
        int_status = PPM_INT_STATUS_OK;
    }
    else
    {
        PPM_LOG_ERROR(("Failed to create title sys string"));
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdatePPSCRecurrTypeFromTimeFreq
*
******************************************************************************/
/*!
*  \brief         This function will update PPSC recurrence type based on TBR
*                 Time frequency type.
*
*  \param[out]    ppsc_recurr_type - Reference to PPSC Recurrence type.
*  \param[in]     tbr_freq_type - TBR Time frequency type.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_UpdatePPSCRecurrTypeFromTimeFreq(PPSC_API_BOOKING_RECURRENCE_TYPE *ppsc_recurr_type,
                                                                     PPM_API_TBR_FREQUENCY_TYPE tbr_freq_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateTimeBasedRecordParams"));
    PPM_LOG_FN_ENTRY();

    switch(tbr_freq_type)
    {
        case PPM_API_TBR_FREQUENCY_TYPE_WEEKLY:
            *ppsc_recurr_type = PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKLY;
            break;

        case PPM_API_TBR_FREQUENCY_TYPE_MONDAY_TO_FRIDAY:
            *ppsc_recurr_type = PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKDAY;
            break;

        case PPM_API_TBR_FREQUENCY_TYPE_DAILY:
            *ppsc_recurr_type = PPSC_API_BOOKING_RECURRENCE_TYPE_DAILY;
            break;

        case PPM_API_TBR_FREQUENCY_TYPE_WEEKEND:
            *ppsc_recurr_type = PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKEND;
            break;

        default:
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_convertToPPSURI
*
******************************************************************************/
/*!
*  \brief         This function will create valid conten identifier. Data
*                   retreived from GSA will not add valid prog id. This API
*                   updates id with content uri info.
*
*  \param[out]    content_identifier - valid content identifier
*  \param[in]     p_title_str - Reference to title plain string.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_convertToPPSURI(PPM_INT_PARAMS *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_TYPE type = CU_CONTENT_TYPE_INVALID;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_convertToPPSURI"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* Get prog_id from request params */
        CU_GetContentType(int_params->content_identifier, &type);

        /* Form valid content uri for DVB and XTV locator */
        if (PPM_INT_STATUS_OK !=
            ( int_status = PPM_DP_GetProgIDFromReqParams(int_params, &prog_id)))
        {
            PPM_LOG_ERROR(("Unable to fetch Program id"));
            break;
        }

        if (DBP_INVALID_PROGRAM_ID == prog_id)
        {
            PPM_LOG_INFO(("Invalid prog id, content unavailable in DB for the given PPS Uri"));
            int_status = PPM_INT_STATUS_OK;
            break;
        }

        int_status =
            PPM_DP_GetPVRContentIdentifier(prog_id, int_params->content_identifier);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to fetch PVR content identifier"));
            break;
        }

        PPM_LOG_INFO(("Updated content_identifier = [%s]", int_params->content_identifier));

        /* Make sure content source is PPS */
        if (OK != CU_GetContentSource(int_params->content_identifier, &content_source))
        {
            PPM_LOG_ERROR(("Failed to fetch content_source for CI [%s]",
                           int_params->content_identifier));
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }

        if (CU_CONTENT_SOURCE_PPS != content_source)
        {
            PPM_LOG_ERROR(("nPVR Agent can delete only those contents with source PPS"));
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }

    }while (0);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_ParseEventNotificationsPayload
*
******************************************************************************/
/*!
*  \brief         This function parse the TMS event notification payload and returns
*                 the structure containing the parsed data
*
*  \param[in]     event_msg1 - message payload
*                 msg_length - payload size
*  \param[out]    event_notifications - structure containing the parsed response
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_ParseTMSEventNotificationsPayload(void         *event_msg1,
                                                               uint32_t     msg_length,
                                                               PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *event_notifications)
{
    PPM_INT_STATUS                  ppm_status = PPM_INT_STATUS_OK;
    uint32_t                        ui_index = 0U;
    JSON_TMS_EVENT_NOTIFICATIONS    l_json_event_notification = {{0U}};
    SYSTEM_STATUS                   status = SYSTEM_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ParseEventNotificationsPayload"));
    PPM_LOG_FN_ENTRY();

    if (SYSTEM_STATUS_IS_OK((status = JSON_PARSER_UTIL_API_ReadObject(
                                            event_msg1,
                                            msg_length,
                                            &ui_index,
                                            &(l_json_event_notification),
                                            PPM_nPVRAgent_FillEventNotifications))))
    {
        ppm_status = PPM_nPVRAgent_PopulateEventNotifications(event_msg1, &l_json_event_notification, event_notifications);
    }
    else
    {
        ppm_status = PPM_INT_STATUS_NOT_OK;
        PPM_LOG_ERROR(("JSON_BASE_ReadObject() failed for event notifications object with 0x%08X", status));
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_FillEventNotifications
*
******************************************************************************/
/*!
*  \brief         This function wiil parse the TMS event notification payload and return
*                 the structure containing the parsed data
*******************************************************************************/
static SYSTEM_STATUS PPM_nPVRAgent_FillEventNotifications(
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
    JSON_TMS_EVENT_NOTIFICATIONS    *event_notification = (((JSON_TMS_EVENT_NOTIFICATIONS *)base_object) + object_index);

    *skip_value = FALSE;
    *value = NULL;

    /* There are no failures, in future it might happen when we add mandatory parameter check */
    status = SYSTEM_STATUS_OK;

    if (JVT_STRING == value_type)
    {
        if (strcmp((const char *)key, (const char *)"notificationHandle") == 0)
        {
            *value = &(event_notification->notification_handle);
        }
        else if (strcmp((const char *)key, (const char *)"eventTime") == 0)
        {
            *value = &(event_notification->event_time);
        }
        else if (strcmp((const char *)key, (const char *)"objectType") == 0)
        {
            *value = &(event_notification->object_type);
        }
        else if (strcmp((const char *)key, (const char *)"eventType") == 0)
        {
            *value = &(event_notification->event_type);
        }
        else if (strcmp((const char *)key, (const char *)"property") == 0)
        {
            *value = &(event_notification->property);
        }
        else if (strcmp((const char *)key, (const char *)"value") == 0)
        {
            *value = &(event_notification->string_value);
        }
        else
        {
            *skip_value = TRUE;
        }
    }
    else if ((JVT_NUMBER == value_type) &&
             (strcmp((const char *)key, (const char *)"value") == 0))
    {
        *value = &(event_notification->int_value);
    }
    else if ((JVT_BOOLEAN == value_type) &&
             (strcmp((const char *)key, (const char *)"value") == 0))
    {
        *value = &(event_notification->bool_value);
    }
    else
    {
        *skip_value = TRUE;
    }

    return (status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_PopulateEventNotifications
*
******************************************************************************/
/*!
*  \brief         This function will convert the parsed event notification payload into
*                 appropriate structure
*
*  \param[in]     event_msg1 - message payload
*                 json_event_notification - parsed payload
*  \param[out]    event_notifications - structure containing the parsed response
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_PopulateEventNotifications(void *event_msg1,
                                                               JSON_TMS_EVENT_NOTIFICATIONS *json_event_notification,
                                                               PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *event_notifications)
{
    PPM_INT_STATUS                  ppm_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_PopulateEventNotifications"));
    PPM_LOG_FN_ENTRY();

    memcpy((void *)&(event_notifications->notification_handle), (void *)&(json_event_notification->notification_handle), sizeof(JSON_STRING_OBJECT));

    event_notifications->event.event_type = PPM_nPVRAgent_ConvertStringToEnums(event_msg1,
                                                    &(json_event_notification->event_type),
                                                    g_ppm_npvr_agent_util_tms_en_event_type,
                                                    PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_END);

    event_notifications->event_time = PPM_nPVRAgent_ConvertTimeStringToSystemTime(event_msg1, &(json_event_notification->event_time));

    event_notifications->object_type = PPM_nPVRAgent_ConvertStringToEnums(event_msg1,
                                                &(json_event_notification->object_type),
                                                g_ppm_npvr_agent_util_tms_en_object_type,
                                                PPM_NPVR_AGENT_UTIL_TMS_EN_OBJECT_TYPE_END);

    if (PPM_NPVR_AGENT_UTIL_TMS_EN_EVENT_TYPE_UPDATED == event_notifications->event.event_type)
    {
        ppm_status = PPM_nPVRAgent_PopulateUpdateEventNotificationProperties(event_msg1,json_event_notification,event_notifications);
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_PopulateUpdateEventNotificationProperties
*
******************************************************************************/
/*!
*  \brief         This function will update the sructure with the property being updated if event type is updated
*
*  \param[in]     event_msg1 - message payload
*                 json_event_notification - parsed payload
*  \param[out]    event_notifications - structure containing the parsed response
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_PopulateUpdateEventNotificationProperties(void *event_msg1,
                                                                              JSON_TMS_EVENT_NOTIFICATIONS *json_event_notification,
                                                                              PPM_NPVR_AGENT_UTIL_TMS_EVENT_NOTIFICATIONS *event_notifications)
{
    PPM_INT_STATUS                  ppm_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_PopulateUpdateEventNotificationProperties"));
    PPM_LOG_FN_ENTRY();

    event_notifications->event.event_info.update.property =
                                    PPM_nPVRAgent_ConvertStringToEnums(event_msg1,
                                                                       &(json_event_notification->property),
                                                                       g_ppm_npvr_agent_util_tms_en_properties,
                                                                       PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END);

    switch(event_notifications->event.event_info.update.property)
    {
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE :
            event_notifications->event.event_info.update.value.state =
                                            PPM_nPVRAgent_ConvertStringToEnums(event_msg1,
                                                                               &(json_event_notification->string_value),
                                                                               g_ppm_npvr_agent_util_tms_en_property_state,
                                                                               PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_STATE_END);
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_START_TIME :
            event_notifications->event.event_info.update.value.start_time =
                                            PPM_nPVRAgent_ConvertTimeStringToSystemTime(event_msg1, &(json_event_notification->string_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORD_DURATION :
            event_notifications->event.event_info.update.value.duration =
                                            PPM_nPVRAgent_ConvertDurationStringToInteger(event_msg1, &(json_event_notification->string_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE :
            event_notifications->event.event_info.update.value.recurrence =
                                            PPM_nPVRAgent_ConvertStringToEnums(event_msg1,
                                                                               &(json_event_notification->string_value),
                                                                               g_ppm_npvr_agent_util_tms_en_property_recurrence,
                                                                               PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECURRENCE_END);
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_START_GAURD_TIME :
            event_notifications->event.event_info.update.value.start_gaurd_time =
                                            PPM_nPVRAgent_ConvertTimeStringToSystemTime(event_msg1, &(json_event_notification->string_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END_GAURD_TIME :
            event_notifications->event.event_info.update.value.end_gaurd_time =
                                            PPM_nPVRAgent_ConvertTimeStringToSystemTime(event_msg1, &(json_event_notification->string_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_PRIORITY :
            event_notifications->event.event_info.update.value.priority = xint64_t_low(&(json_event_notification->int_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_AUTO_DELETE_DAYS :
            event_notifications->event.event_info.update.value.auto_delete_days = xint64_t_low(&(json_event_notification->int_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_RECORDINGS_TO_KEEP :
            event_notifications->event.event_info.update.value.recordings_to_keep = xint64_t_low(&(json_event_notification->int_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_TYPE :
            event_notifications->event.event_info.update.value.link_episode_type =
                                            PPM_nPVRAgent_ConvertStringToEnums(event_msg1,
                                                                               &(json_event_notification->string_value),
                                                                               g_ppm_npvr_agent_util_tms_en_property_link_episode,
                                                                               PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_EPISODE_END);
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_TYPE :
            event_notifications->event.event_info.update.value.link_channel_type =
                                            PPM_nPVRAgent_ConvertStringToEnums(event_msg1,
                                                                               &(json_event_notification->string_value),
                                                                               g_ppm_npvr_agent_util_tms_en_property_link_channel,
                                                                               PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LINK_CHANNEL_VALUE_END);
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_IS_SYNCHRONISED :
            event_notifications->event.event_info.update.value.is_synchronised = json_event_notification->bool_value?true:false;
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_KEEP :
            event_notifications->event.event_info.update.value.keep = json_event_notification->bool_value?true:false;
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_LOCK :
            event_notifications->event.event_info.update.value.lock = json_event_notification->bool_value?true:false;
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_PLAYABLE :
            event_notifications->event.event_info.update.value.playable = json_event_notification->bool_value?true:false;
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_BOOKING_PENDING :
            event_notifications->event.event_info.update.value.booking_pending = json_event_notification->bool_value?true:false;
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END_AVAILABILITY :
            event_notifications->event.event_info.update.value.end_availability = PPM_nPVRAgent_ConvertTimeStringToSystemTime(event_msg1, &(json_event_notification->string_value));
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_ASSET_EXPIRATION :
            event_notifications->event.event_info.update.value.assset_expiration = PPM_nPVRAgent_ConvertTimeStringToSystemTime(event_msg1, &(json_event_notification->string_value));
            break;
       case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_IS_VIEWED :
                event_notifications->event.event_info.update.value.is_viewed =json_event_notification->bool_value?true:false;
            break;
        case PPM_NPVR_AGENT_UTIL_TMS_EN_UPDATE_PROPERTY_END :
            break;
        default :
            break;
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_ConvertStringToEnums
*
******************************************************************************/
/*!
*  \brief         This function will convert string into corresponding enum value
*
*  \param[in]     event_msg1 - message payload
*                 str_obj - string to be mapped
*                 str_array - string mapping array
*                 array_size - size of string array
*
*  \return        enum corresponding to the string
******************************************************************************/
static uint32_t PPM_nPVRAgent_ConvertStringToEnums(void *event_msg1,
                                                   JSON_STRING_OBJECT *str_obj,
                                                   char **str_array, uint32_t array_size)
{
    uint8_t                     str[PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_PROPERTY_STR_LENGTH] = "";
    uint32_t                    ui_index = 0U;
    uint32_t                    ret_value = 0U;

    if ((str_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (str_obj->length < PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_PROPERTY_STR_LENGTH))
    {
        memset((void *)str, 0x00, (size_t)((str_obj->length)+1));
        memcpy((void *)str, (void *)&(event_msg1[str_obj->start_index]), (size_t)(str_obj->length));

        for (ui_index = 0U; ui_index < array_size;ui_index++)
        {
            if (0 == strcmp ((char *)str, (char *)str_array[ui_index]))
            {
                ret_value = ui_index;
                break;
            }
        }
    }

    return ret_value;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_ConvertTimeStringToSystemTime
*
******************************************************************************/
/*!
*  \brief         This function will convert string into corresponding system time time date
*
*  \param[in]     event_msg1 - message payload
*                 str_obj - string to be mapped
*
*  \return        system time time date corresponding to the string
******************************************************************************/
static SYSTEMTIME_TIMEDATE PPM_nPVRAgent_ConvertTimeStringToSystemTime(void *event_msg1, JSON_STRING_OBJECT *str_obj)
{
    uint8_t                     time_str[PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_TIME_STR_LENGTH] = "";
    uint32_t                    year = 0;
    uint32_t                    month = 0;
    uint32_t                    day = 0;
    uint32_t                    hour = 0;
    uint32_t                    minute = 0;
    uint32_t                    second = 0;
    SYSTEMTIME_CLOCK_CALENDAR   clock_calendar;
    SYSTEMTIME_TIMEDATE         sys_time = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEM_STATUS               systime_status = SYSTEMTIME_STATUS_FAILED;

    if ((str_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (str_obj->length < PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_TIME_STR_LENGTH))
    {
        memset((void *)time_str, 0x00, (size_t)((str_obj->length)+1));
        memcpy((void *)time_str,(void *)&event_msg1[str_obj->start_index], str_obj->length);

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
    }

    return sys_time;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_ConvertDurationStringToInteger
*
******************************************************************************/
/*!
*  \brief         This function will convert string into corresponding time in seconds
*
*  \param[in]     event_msg1 - message payload
*                 duration_obj - string to be mapped
*
*  \return        duration in seconds
******************************************************************************/
static uint32_t PPM_nPVRAgent_ConvertDurationStringToInteger(void *event_msg1, JSON_STRING_OBJECT *duration_obj)
{
    uint8_t                     duration_str[PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_TIME_STR_LENGTH] = "";
    uint32_t                    duration = 0;
    uint32_t                    dur_hours = 0;
    uint32_t                    dur_mins = 0;
    uint32_t                    dur_seconds = 0;

    if ((duration_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (duration_obj->length < PPM_NPVR_AGENT_UTIL_MAX_TMS_EN_TIME_STR_LENGTH))
    {
        memset((void *)duration_str, 0x00, (size_t)((duration_obj->length)+1));
        memcpy((void *)duration_str, (void *)&(event_msg1[duration_obj->start_index]), duration_obj->length);

        sscanf((char *)duration_str, JSON_CTLGITEM_PPSC_DURATION_SCAN_STRING,
                        (unsigned int *)&(dur_hours),
                        (unsigned int *)&(dur_mins),
                        (unsigned int *)&(dur_seconds));

        duration = dur_hours * SECONDS_PER_HOUR + dur_mins * SECONDS_PER_MINUTE + dur_seconds;
    }

    return duration;
}

