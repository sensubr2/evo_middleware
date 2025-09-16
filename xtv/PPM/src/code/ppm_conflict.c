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
*  Task/Module Name    : PPM conflict module
*  File Name           : ppm_conflict.c
*  Author              : Ashwin N
*  Originated          :
*
*  Description         : Module deals with checking of conflict with URCM
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"

#include "urcm.h"
/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apippm.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_task.h"
#include "ppm_event.h"
#include "ppm_agents.h"
#include "ppm_local_agent.h"
#include "ppm_conflict.h"
#include "ppm_log.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

static PPM_INT_STATUS CreateURCMConflictInitiator(PPM_INT_PARAM_LIST *int_param_list,
                                                  URCM_CONFLICT_INITIATOR *initiator,
                                                  bool *conflict_check_required);

static URCM_STATUS PPM_URCM_CheckConflictActionClbk(URCM_RESPONSE           *response,
                                                    URCM_TARGET_CONFLICT_STATUS *targets,
                                                    USHORT                 no_of_targets);

static PPM_INT_STATUS GetURCMRequestTypeFromAddRequestParams(
                                        PPM_ADD_REQUEST_PARAMS *add_params,
                                        URCM_REQUEST_TYPE *request_type);

static PPM_INT_STATUS MapUpdateTypeToURCMRequestType(
                                PPM_API_BOOKING_UPDATE_TYPE update_type,
                                URCM_REQUEST_TYPE *request_type);

void FillURCMTBRInfo(PPM_API_TBR_INFO *tbr_info, URCM_TBR_INFO *urcm_tbr_info);

static PPM_INT_STATUS GetURCMtarget(PPM_INT_PARAMS *param, URCM_TARGET *target
);

static PPM_INT_STATUS DoesConflictExist(URCM_TARGET_CONFLICT_STATUS *targets,
                                        USHORT no_of_targets,
                                        PPM_AGENT_MASK *ppm_agent_mask,
                                        PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_INT_STATUS GetPPMAgentMaskFromURCMTarget(URCM_TARGET_TYPE urcm_target_type,
                                                    PPM_AGENT_MASK *ppm_agent_mask);

/******************************************************************************
*  Function Name : PPM_Conflict_ValidateAndTriggerConflictCheck
******************************************************************************/
/*!
*  \brief         Check for booking conflict with URCM. This will check
*                 whether conflcit check is required. If required, fill
*                 URCM conflict initiator and check for conflcit with URCM.
*
*  \param[in]     request_handle - request handle corresponding to which
*                 conflict needs to be checked.
*
*  \param[out]     triggered - Whether conflict check is triggered
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Conflict_ValidateAndTriggerConflictCheck(
                                        PPM_API_REQUEST_HANDLE request_handle,
                                        bool *triggered)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *session = NULL;
    URCM_CONFLICT_INITIATOR urcm_conflict_initiator = {0};
    URCM_TARGET urcm_target = {0};
    bool conflict_check_required = false;

    PPM_DECLARE_FUNCTION(("CheckConflict"));
    PPM_LOG_FN_ENTRY();

    urcm_conflict_initiator.target = &urcm_target;

    if ((PPM_INT_STATUS_OK == PPM_GetRequestSession(request_handle, &session))
         && (PPM_INT_STATUS_OK ==
             CreateURCMConflictInitiator(session->int_param_list,
                                         &urcm_conflict_initiator,
                                         &conflict_check_required)))
    {
        if (true == conflict_check_required)
        {
            if (URCM_STATUS_OK ==
                URCM_CheckConflict(&urcm_conflict_initiator,
                                   PPM_URCM_CheckConflictActionClbk,
                                   (URCM_USER_TAG)(ULONG)request_handle))
            {
                *triggered = true;
                int_status = PPM_INT_STATUS_OK;
            }
        }
        else
        {
            *triggered = false;
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/***********************Static functions *******************************/
static PPM_INT_STATUS CreateURCMConflictInitiator(PPM_INT_PARAM_LIST *int_param_list,
                                                  URCM_CONFLICT_INITIATOR *initiator,
                                                  bool *conflict_check_required)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

        PPM_DECLARE_FUNCTION(("CreateURCMConflictInitiator"));
        PPM_LOG_FN_ENTRY();

    if ((NULL != int_param_list) && (NULL != int_param_list->int_params))
    {
        if ((NULL != int_param_list->int_params->common_params) &&
            (true == int_param_list->int_params->common_params->ignore_conflict))
        {
            *conflict_check_required = false;
        }
        else if ((PPM_API_REQUEST_OPERATION_TYPE_ADD ==
                        int_param_list->int_params->request_type) &&
                 (NULL != int_param_list->int_params->req_params.add))
        {
            int_status =
                GetURCMRequestTypeFromAddRequestParams(
                    int_param_list->int_params->req_params.add,
                    &(initiator->request_type));
        }
        else if ((PPM_API_REQUEST_OPERATION_TYPE_UPDATE ==
                        int_param_list->int_params->request_type) &&
                 (NULL != int_param_list->int_params->req_params.update))
        {
            int_status =
                MapUpdateTypeToURCMRequestType(
                        ((int_param_list->int_params->req_params.update)->update_type),
                         &(initiator->request_type));
        }

        if (PPM_INT_STATUS_OK == int_status)
        {
            int_status = GetURCMtarget(int_param_list->int_params,
                                       initiator->target);

            if (PPM_INT_STATUS_OK == int_status)
            {
                *conflict_check_required = true;

                if ((URCM_REQUEST_TYPE_TBR == initiator->request_type) &&
                    (NULL != (int_param_list->int_params->req_params.add)->tbr_info))
                {
                    FillURCMTBRInfo(
                        (int_param_list->int_params->req_params.add)->tbr_info,
                        &((initiator->request_info).tbr_info));
                }
                initiator->content_identifier =
                    int_param_list->int_params->content_identifier;
                initiator->content_identifier_len =
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                    strlen((const char *)int_param_list->int_params->content_identifier);
#else
                    strlen(int_param_list->int_params->content_identifier);
#endif
            }
        }
        else
        {
            *conflict_check_required = false;
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

static PPM_INT_STATUS GetURCMRequestTypeFromAddRequestParams(
                                        PPM_ADD_REQUEST_PARAMS *add_params,
                                        URCM_REQUEST_TYPE *request_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("GetURCMRequestTypeFromAddRequestParams"));
    PPM_LOG_FN_ENTRY();

    switch (add_params->booking_type)
    {
    case PPM_API_BOOKING_TYPE_RECORD :
        if (add_params->booking_recurrence == PPM_API_BOOKING_RECURRENCE_MULTIPLE)
        {
            /* Series case, no conflict check is required */
            int_status = PPM_INT_STATUS_NOT_OK;
        }
        else
        {
            if (PPM_API_BOOKING_STRATEGY_TIMEBASE == add_params->booking_strategy)
            {
                *request_type = URCM_REQUEST_TYPE_TBR;
            }
            else
            {
                *request_type = URCM_REQUEST_TYPE_RECORD;
            }
        }
        break;
    case PPM_API_BOOKING_TYPE_REMIND :
        *request_type = URCM_REQUEST_TYPE_REMIND;
        break;
    case PPM_API_BOOKING_TYPE_DOWNLOAD :
        *request_type = URCM_REQUEST_TYPE_PDL;
        break;
    case PPM_API_BOOKING_TYPE_TRANSCODE :
        *request_type = URCM_REQUEST_TYPE_TRANSCODE;
        break;

    default :
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

static PPM_INT_STATUS MapUpdateTypeToURCMRequestType(
                                    PPM_API_BOOKING_UPDATE_TYPE update_type,
                                    URCM_REQUEST_TYPE *request_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("MapUpdateTypeToURCMRequestType"));
    PPM_LOG_FN_ENTRY();

    switch (update_type)
    {
    case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD :
        *request_type = URCM_REQUEST_TYPE_RECORD;
        break;
    case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND :
        *request_type = URCM_REQUEST_TYPE_REMIND;
        break;
    /* Below use case is for moving content from network quota(PVOD) to user
       quota(PDL). In legacy flow, check is done by EPG */
    case PPM_API_BOOKING_UPDATE_TYPE_XPUSH_TO_PDL :
        *request_type = URCM_REQUEST_TYPE_QUOTA_TRANSFER;
        break;
    default :
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

void FillURCMTBRInfo(PPM_API_TBR_INFO *tbr_info, URCM_TBR_INFO *urcm_tbr_info)
{
    urcm_tbr_info->start_time = tbr_info->start_date_time;
    urcm_tbr_info->duration = tbr_info->duration;
}

static PPM_INT_STATUS GetURCMtarget(PPM_INT_PARAMS *param, URCM_TARGET *target)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("GetURCMtarget"));
    PPM_LOG_FN_ENTRY();

    switch (param->target_type)
    {
    case PPM_API_TARGET_TYPE_ANY :
        target->target_type = URCM_TARGET_TYPE_ANY;
        break;
    case PPM_API_TARGET_TYPE_LOCAL_PVR :
        target->target_type = URCM_TARGET_TYPE_LOCAL_PVR;
        break;
    case PPM_API_TARGET_TYPE_NPVR :
        target->target_type = URCM_TARGET_TYPE_NPVR;
        break;
    case PPM_API_TARGET_TYPE_HOMENETWORK_PVR :
        target->target_type = URCM_TARGET_TYPE_HOMENETWORK_PVR;
        break;
    default :
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    if ((PPM_INT_STATUS_OK == int_status) && (NULL != param->target.pString))
    {
        target->target_identifier = param->target.pString;
        target->target_identifier_len = param->target.string_len;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

static URCM_STATUS PPM_URCM_CheckConflictActionClbk(URCM_RESPONSE           *response,
                                                    URCM_TARGET_CONFLICT_STATUS *targets,
                                                    USHORT                 no_of_targets)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_RESPONSE_EXTRA_INFO extra_info = {0};
    PPM_CONFLCIT_DATA conflict_data = {0};
    PPM_AGENT_MASK ppm_agent_mask = PPM_AGENT_ERROR_MASK;

    PPM_DECLARE_FUNCTION(("PPM_URCM_CheckConflictActionClbk"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != response) && (NULL != targets)
        && (URCM_STATUS_OK == response->req_status))
    {
        if (PPM_INT_STATUS_OK ==
            DoesConflictExist(targets, no_of_targets, &ppm_agent_mask, &extra_info))
        {
            if (PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK == extra_info.type)
            {
                conflict_data.conflict_exists = true;
                conflict_data.ppm_agent_mask = ppm_agent_mask;
                conflict_data.extra_info = extra_info;
            }
            else
            {
                conflict_data.conflict_exists = false;
            }
            conflict_data.request_handle =
                (PPM_API_REQUEST_HANDLE)(ULONG)response->user_tag;

            int_status = PPM_PostEventToPPMTask(PPM_EVENT_CONFLICT,
                          (void *)&conflict_data, sizeof(conflict_data));

        }
    }

    if ((PPM_INT_STATUS_OK != int_status) && (NULL != response))
    {
        if(response->req_status == URCM_STATUS_METADATA_NOT_AVAILABLE)
        {
            int_status = PPM_INT_STATUS_METADATA_MISSING;
        }
        PPM_Agent_RequestExecResponse((PPM_API_REQUEST_HANDLE)(ULONG)response->user_tag,
                                      PPM_AGENT_ERROR_MASK, int_status, NULL);
        PPM_LOG_ERROR(("PPM_URCM_CheckConflictActionClbk : ERROR"));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (PPM_INT_STATUS_OK == int_status) ? URCM_STATUS_OK : URCM_STATUS_ERROR;
}

static PPM_INT_STATUS DoesConflictExist(URCM_TARGET_CONFLICT_STATUS *targets,
                                        USHORT no_of_targets,
                                        PPM_AGENT_MASK *ppm_agent_mask,
                                        PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t idx = 0;

    PPM_DECLARE_FUNCTION(("DoesConflictExist"));
    PPM_LOG_FN_ENTRY();

    for (idx = 0; idx < no_of_targets; idx++)
    {
        if (URCM_STATUS_OK == targets[idx].target_status)
        {
            int_status = PPM_INT_STATUS_OK;
            if ((URCM_CONFLICT_MASK_START != targets[idx].conflict_mask) &&
                (NULL != targets[idx].target))
            {
                int_status = GetPPMAgentMaskFromURCMTarget(targets[idx].target->target_type,
                                                           ppm_agent_mask);
                if (PPM_INT_STATUS_OK == int_status)
                {
                    extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK;
                    extra_info->info.conflict_mask = targets[idx].conflict_mask;
                    break;
                    /* Handles only one target as of now. Need to re-look
                       for MRDVR & ANY cases */
                }
            }
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

static PPM_INT_STATUS GetPPMAgentMaskFromURCMTarget(URCM_TARGET_TYPE urcm_target_type,
                                                    PPM_AGENT_MASK *ppm_agent_mask)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    switch (urcm_target_type)
    {
    case URCM_TARGET_TYPE_LOCAL_PVR :
        *ppm_agent_mask = PPM_AGENT_LOCAL_MASK;
        break;
    case URCM_TARGET_TYPE_NPVR :
        *ppm_agent_mask = PPM_AGENT_NPVR_MASK;
        break;
    case URCM_TARGET_TYPE_HOMENETWORK_PVR :
        *ppm_agent_mask = PPM_AGENT_MRDVR_MASK;
        break;
    case URCM_TARGET_TYPE_ANY :
        *ppm_agent_mask = PPM_AGENT_LOCAL_MASK | PPM_AGENT_NPVR_MASK | PPM_AGENT_MRDVR_MASK;
        break;
    default :
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    return int_status;
}

