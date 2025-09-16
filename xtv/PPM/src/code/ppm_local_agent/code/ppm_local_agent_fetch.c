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
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_local_agent_fetch.c
 *  Author              : Pravallika Choudhary T
 *  Originated          :
 *
 *  Description         : PPM Local Agent Fetch implementation
 *
 ******************************************************************************/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "locator.h"
#include "apisvm.h"
#include "service_common.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiprov.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include "client_cfg.h"

/* LPS includes */
#include "lpsapi_common.h"
#include "lpsapi_book.h"

/* cmcf includes */
#include "diag_log.h"

/* PPM */
#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_log.h"
#include "ppm_local_agent_fetch.h"

/*-----------------------------S T A T I C-----------------------------------*/

static PPM_INT_STATUS GetDiskSpaceInfo(PPM_API_DISK_DETAILS *disk_space,PPM_API_DISK_PARTITION_TYPE partion_type);

/******************************************************************************
*  Function Name : PPM_LocalAgent_Fetch
******************************************************************************/
/*!
*  \brief         PPM Fetch information
*
*  \param[in]     request_handle - request handle from PPM_API_CreateRequest
*  \param[in]     int_params_arr - Array of fetch param
*  \param[out]    extra_info     - Response extra info
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_Fetch(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                PPM_INT_PARAMS_ARR           *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO  *extra_info)
{
    PPM_INT_STATUS status = PPM_INT_STATUS_NOT_OK;
    PPM_API_DISK_PARTITION_TYPE partition_type = PPM_API_DISK_PARTITION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_Fetch"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if ((NULL == int_params_arr) || (NULL == extra_info))
        {
            status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        if (PPM_PMASK_CHECK(int_params_arr[0]->pmask,
                            PPM_API_PARAMETER_TYPE_DISK_PARTITION))
        {
            partition_type = int_params_arr[0]->req_params.fetch->req_params.disk_partition_type;
            if (PPM_INT_STATUS_OK == (status = GetDiskSpaceInfo(&(extra_info->info.disk_details), partition_type)))
            {
                extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS;
            }
        }

    }while(false);

    PPM_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
*  Function Name : GetDiskSpaceInfo
******************************************************************************/
/*!
*  \brief         Get disk space info for given partition type.
*
*  \param[in]     partion_type
*  \param[out]    disk_space   - booked_space,used_space,free_space
                                 and total_space of disk.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS GetDiskSpaceInfo(PPM_API_DISK_DETAILS *disk_space,PPM_API_DISK_PARTITION_TYPE partition_type)
{
    PPM_INT_STATUS status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XDURATION total_duration = 0;
    XDURATION used_duration = 0;
    XDURATION booked_duration = 0;

    PPM_DECLARE_FUNCTION(("GetDiskSpaceInfo"));
    PPM_LOG_FN_ENTRY();

    if (XSTATUS_OK != (xstatus = XQUOTA_GetMaxSizeInSeconds(partition_type, &total_duration)))
    {
        PPM_LOG_ERROR(("XQUOTA_GetMaxSizeInSeconds failed with status = [%d]", xstatus));
    }
    else if (XSTATUS_OK != (xstatus = XQUOTA_GetUsedSizeInSeconds(partition_type, &used_duration)))
    {
        PPM_LOG_ERROR(("XQUOTA_GetUsedSizeInSeconds failed with status = [%d]", xstatus));
    }
    else if (XSTATUS_OK != (xstatus = LPS_API_XCtlgGetApproxEstimatedDiskDuration(&booked_duration)))
    {
        PPM_LOG_ERROR(("LPS_API_XCtlgGetApproxEstimatedDiskDuration failed with status = [%d]", xstatus));
    }
    else
    {
        /*If an event of total duration 15min is recording currently , and 10mins out of it is
        already recorded then 10mins is included in used space.But remaining 5mins is not
        included in booked space. This has to be corrected in future */
        disk_space->total_duration = total_duration;
        disk_space->used_duration = used_duration;
        disk_space->booked_duration = booked_duration;
        disk_space->free_duration = (disk_space->total_duration - disk_space->used_duration);
        PPM_LOG_INFO(("total_duration[%lld] used_duration[%lld] booked_duration[%lld] free_duration[%lld]",
            disk_space->total_duration,disk_space->used_duration,disk_space->booked_duration,disk_space->free_duration));
        status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(status);
    return status;

}

