/*****************************************************************************
*  Copyright (c) 2013  : CISCO Video Technologies Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Content Streaming And Transcoding, Sync and Go
*  Task/Module Name       : UMS Data Manager, Transform(TFM) Plugin
*  File Name              : ums_tfm_dm_plugin_api.c
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This source file contains Transform Plugin
                            API module implementation, handles sending responses
                            to UMS
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "coredbg.h"
#include "enqutils.h"
#include "descutils.h"
#include "upnp_mgr.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"

#include "ums_cds.h"
#include "ums_tfm.h"
#include "ums_tfm_dm_plugin.h"
#include "ums_tfm_dm_plugin_cbs.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

extern UMS_TFM_DM_PLUGIN_MASTER g_tfm_plugin_master;

/*******************************************************************************
 *  @func UMS_TFM_DM_SendStartTfmRespToUMS
 *  @brief function sends response to UMS for the requested action(Start Transcode).
 *  @param[in] priv_data - request handle passed as private data to engine.
 *  @param[in] upnp_error_code - upnp error code
 *  @param[in] booking_id - booking id of the transcode item

 *  @retval #OK/NOT_OK
********************************************************************************/
STATUS UMS_TFM_DM_SendStartTfmRespToUMS(ULONG priv_data, ULONG upnp_error_code, ULONG booking_id)
{
    STATUS status = OK;
    SYSTEM_STATUS ums_status = UMS_TFM_STATUS_FAILED;
    char *trans_id = NULL;

    if(0u != upnp_error_code)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"error from engine"));
    }
    else
    {
        /* allocate memory for trans id string */
        trans_id = UPNP_MGR_MemoryAllocate(TFM_MAX_TRANSFORM_ID_LEN);

        if(NULL != trans_id)
        {
            if(OK != UMS_TFM_DM_CreateTransformID(booking_id, (char *)trans_id))
            {
                status = NOT_OK;
                UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_CreateTransformID failed"));
            }
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation failed"));
        }
    }

    /* Send Start Transform response to UMS */
    ums_status = UMS_TFM_StartTransfmTaskResp((void *)priv_data,
                                            (const UMS_String)trans_id,
                                            (uint32_t)upnp_error_code);
    if(UMS_TFM_STATUS_OK != ums_status)
    {
        status = NOT_OK;
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_StartTransfmTaskResp failed: ums_status = %u", ums_status));
    }

    /* Free allocated memory */
    if(NULL != trans_id)
    {
        UPNP_MGR_MemoryFree((void *)trans_id);
    }

    return (status);
}

/*******************************************************************************
 *  @func UMS_TFM_DM_SendCancelTfmRespToUMS
 *  @brief function sends response to UMS for the requested action(Cancel Transcode).
 *  @param[in] priv_data - request handle passed as private data to engine.
 *  @param[in] upnp_error_code - upnp error code

 *  @retval #OK/NOT_OK
********************************************************************************/
STATUS UMS_TFM_DM_SendCancelTfmRespToUMS(ULONG priv_data, ULONG upnp_error_code)
{
    STATUS status = OK;
    SYSTEM_STATUS ums_status = UMS_TFM_STATUS_FAILED;

    /* Send Cancel Transform response to UMS */
    ums_status = UMS_TFM_CancelTransfmTaskResp((void *)priv_data, upnp_error_code);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        status = NOT_OK;
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_SendCancelTfmRespToUMS failed: ums_status = %u", ums_status));
    }

    return (status);
}

/*******************************************************************************
 *  @func UMS_TFM_DM_SendGetQueuePositionRespToUMS
 *  @brief function sends response to UMS for the requested action(Get Transcode
            Item's Queue position).
 *  @param[in] priv_data - request handle passed as private data to engine.
 *  @param[in] queue_position - position of the item in queue.
 *  @param[in] queue_size - size of the transcoding queue.
 *  @param[in] upnp_error_code - upnp error code

 *  @retval #OK/NOT_OK
********************************************************************************/
STATUS UMS_TFM_DM_SendGetQueuePositionRespToUMS(ULONG priv_data,
                                                ULONG queue_position,
                                                ULONG queue_size,
                                                ULONG upnp_error_code)
{
    STATUS status = OK;
    SYSTEM_STATUS ums_status = UMS_TFM_STATUS_FAILED;

    /* Send Get Transform Item Queue Position response to UMS */
    ums_status = UMS_TFM_GetTransfmTaskQueuePositionResp((void *)priv_data,
                                                            queue_position,
                                                            queue_size,
                                                            upnp_error_code);
    if(UMS_TFM_STATUS_OK != ums_status)
    {
        status = NOT_OK;
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,
                                "UMS_TFM_GetTransfmTaskQueuePositionResp failed: ums_status = %u", ums_status));
    }

    return (status);
}

/*******************************************************************************
 *  @func UMS_TFM_DM_SendSetQueuePositionRespToUMS
 *  @brief function sends response to UMS for the requested action(Set Transcode
        Queue Position).
 *  @param[in] priv_data - request handle passed as private data to engine.
 *  @param[in] upnp_error_code - upnp error code

 *  @retval #OK/NOT_OK
********************************************************************************/
STATUS UMS_TFM_DM_SendSetQueuePositionRespToUMS(ULONG priv_data, ULONG upnp_error_code)
{
    STATUS status = OK;
    SYSTEM_STATUS ums_status = UMS_TFM_STATUS_FAILED;

    /* Send Set Transform Item Queue Position response to UMS */
    ums_status = UMS_TFM_SetTransfmTaskQueuePositionResp((void *)priv_data, upnp_error_code);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        status = NOT_OK;
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,
                    "UMS_TFM_SetTransfmTaskQueuePositionResp failed: ums_status = %u", ums_status));
    }

    return (status);
}

/*******************************************************************************
 *  Function Name : UMS_TFM_DM_HandleTransformResponse
 *  Description   : Handles the response of a transforms request
 *  Parameters    : [in]req_action - request action id
                    [in]priv_data - private data sent in the request
                    [in]bits_processed - number of bits read from the descriptor
                    [In]response_desc - The pointer holding the response descriptor
                    [in]upnp_error_code - mapped upnp error code
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 ******************************************************************************/
STATUS UMS_TFM_DM_HandleTransformResponse(USHORT req_action, ULONG priv_data,
                                    UBYTE *response_desc, USHORT bits_processed,
                                    uint32_t upnp_error_code)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_SYNC_AND_GO
    ULONG booking_id = 0u;
    ULONG queue_pos = 0u; /* 0 is a invalid value as queue position starts from 1 */
    ULONG queue_size = 0u;
#endif

#ifdef ENABLE_SYNC_AND_GO

    /* handle action specific response */
    switch(req_action)
    {
        case CDS_ACTION_TFM_TRANSCODE_OBJECT:
            if(0u == upnp_error_code)
            {
                /* Retrieve Transform ID from desc */
                booking_id = RetrieveLongFromSection(response_desc, &bits_processed);
            }

            /* start transform response */
            status = UMS_TFM_DM_SendStartTfmRespToUMS(priv_data, upnp_error_code, booking_id);
            break;
        case CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT:
            /* cancel transform response */
            status = UMS_TFM_DM_SendCancelTfmRespToUMS(priv_data, upnp_error_code);
            break;
        case CDS_ACTION_TFM_GET_TRANSCODE_POSITION:
            /* action is success only then retrieve the pos & size fields */
            if(0u == upnp_error_code)
            {
                /* Retrieve Item Queue Position from desc */
                queue_pos = RetrieveLongFromSection(response_desc, &bits_processed);

                /* Retrieve Queue Size from desc */
                queue_size = RetrieveLongFromSection(response_desc, &bits_processed);
            }

            /* get trancode item queue position transform response */
            status = UMS_TFM_DM_SendGetQueuePositionRespToUMS(priv_data, queue_pos, queue_size, upnp_error_code);
            break;
        case CDS_ACTION_TFM_SET_TRANSCODE_POSITION:
            /* set trancode item queue position transform response */
            status = UMS_TFM_DM_SendSetQueuePositionRespToUMS(priv_data, upnp_error_code);
            OSSemPost(g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem);
            break;
        default:
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE ,INS_FILE_LINE,"UMS_DM_PLANNER_PLUGIN_HandleCDSResp","Illegal action request id"));
            break;
    }
#endif

    return (status);
}


