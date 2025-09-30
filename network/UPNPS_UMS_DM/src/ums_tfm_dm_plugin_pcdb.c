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
*  Task/Module Name       : UMS Data Manager, Transform Plugin
*  File Name              : ums_tfm_dm_plugin_pcdb.c
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This source file contains Transform Plugin
                            module implementation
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
#include "device.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"

#include "apitype.h"
#include "coredbg.h"
#include "apixdbg.h"

#include "enqutils.h"
#include "descutils.h"

#include "pcdbif_ext.h"
#include "pcdbif.h"

#include "ums_cds.h"
#include "ums_tfm.h"
#include "ums_tfm_dm_plugin.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/* global tfm plugin master variable */
extern UMS_TFM_DM_PLUGIN_MASTER g_tfm_plugin_master;

/*******************************************************************************
 *  @brief Notifies TransformStatus update to UMS if applicable.
 *  @param[in] session_handle - PCDB monitor session handle
 *  @param[in] notification_type - notification type for which the update to be notified
 *  @param[in] update_seq_no - PCDB sequence no. to identify the update
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
********************************************************************************/

static STATUS NotifyStatusUpdate(PCDB_SESSION_HANDLE session_handle,
                                 PCDB_EVENT_TYPE notification_type,
                                 PCDB_UPDATE_SEQ_NO update_seq_no)
{
    UMS_TFM_DM_STATUS_HANDLE *tfm_update_handle = NULL;
    STATUS ret_status = NOT_OK;

    tfm_update_handle = UPNP_MGR_MemoryAllocate(sizeof(*tfm_update_handle));

    if (NULL != tfm_update_handle)
    {
        memset(tfm_update_handle, 0 , sizeof(*tfm_update_handle));

        ret_status = RetrieveUpdatedProgramIds(session_handle,
                                               notification_type,
                                               update_seq_no,
                                               &tfm_update_handle->rec_prog_id_list,
                                               &tfm_update_handle->rec_prog_id_count);

        if ((OK == ret_status) && (tfm_update_handle->rec_prog_id_count > 0))
        {
            tfm_update_handle->session_handle = session_handle;
            tfm_update_handle->update_seq_no = update_seq_no;

            /* Just notify the update to UMS , actual updates are retrieved in
               UMS_TFM_DM_Plugin_GetTransformStatus callback */
            if (UMS_TFM_TransfmStatusUpdate(tfm_update_handle) != UMS_TFM_STATUS_OK)
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                 "Failed to notify UMS for notification type %u ",
                                 notification_type));

                PCDB_ResultList_Free(tfm_update_handle->rec_prog_id_list);
                UPNP_MGR_MemoryFree(tfm_update_handle);
            }
        }
        else
        {
            UPNP_MGR_MemoryFree(tfm_update_handle);
        }
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *  @func UMS_TFM_DM_PLUGIN_PCDBSearchStatusCB
 *  @brief Callback registered for for search status notification
 *
 *  @param[in] session_handle - PCDB search session handle
 *  @param[in] search_status - current search status
 *  @param[in] num_results - num of results returned in the result
 *  @param[in] user_data - user data passed in PCDB_StartSearch
 *  @retval #XSTATUS_OK - If successful
 *  @retval #X_ERROR - If failed
 ******************************************************************************/
XSTATUS UMS_TFM_DM_PLUGIN_PCDBSearchStatusCB (
                                            PCDB_SESSION_HANDLE session_handle,
                                            PCDB_SEARCH_STATUS search_status,
                                            XULONG num_results,
                                            PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS pcdbStat = XSTATUS_OK;
    UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO *handle =
                        (UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO *)user_data;

    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"session_handle = %u , search_status = %u num_results = %u",
                       session_handle, search_status, num_results));

    /* The callback for the Update monitor session and normal search session is same
       hence the callback for update session is ignored */
    if (session_handle != PCDB_INVALID_SESSION_HANDLE)
    {
        if (handle->search_handle == session_handle)
        {
            switch(search_status)
            {
                case PCDB_SEARCH_STATUS_INITIATED:
                {
                    handle->actual_num_results = 0;   /* initialized */
                }
                break;
                case PCDB_SEARCH_STATUS_COMPLETED:
                case PCDB_SEARCH_STATUS_PARTIAL:
                {
                    handle->search_status = search_status;
                    handle->actual_num_results = num_results;
                    OSSemPost(g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem);
                }
                break;
                case PCDB_SEARCH_STATUS_INTERRUPTED:
                case PCDB_SEARCH_STATUS_FAILED:
                {
                    handle->search_status = search_status;
                    OSSemPost(g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem);
                }
                break;
                case PCDB_SEARCH_STATUS_CLOSED:
                {
                    /* This status is posted only once call PCDB_CloseSearch which
                       will happen after the semaphore is posted on one of the
                       above cases . Hence no sempost is necessary here.
                       So Just Release the search handle if the search closed */
                    UMS_TFM_FreeSearchSessionHandle(handle);
                }
                break;
                default:
                break;
            }
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Invalid session handle"));
        }
    }
    return pcdbStat;
}

/*******************************************************************************
 *  PCDB Callback registered for for update status notification
 *
 *  param[in] session_handle - PCDB update session handle
 *  param[in] update_seq_no  - sequence number of the updates
 *  Returns #XSTATUS_OK      - If successful
 *
 ******************************************************************************/
XSTATUS UMS_TFM_DM_PLUGIN_PCDBNotifyBatchUpdateCB(PCDB_SESSION_HANDLE session_handle,
                                                  PCDB_UPDATE_SEQ_NO update_seq_no)
{
    UMS_TFM_DM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    __FUNCTION__,"session_handle = %u , update_seq_no = %u",
                       session_handle, update_seq_no));

    if (session_handle == g_tfm_plugin_master.update_monitor_session_handle)
    {
        NotifyStatusUpdate(session_handle,
                           PCDB_EVENT_TYPE_TRANSCODE_ADDED,
                           update_seq_no);

        NotifyStatusUpdate(session_handle,
                           PCDB_EVENT_TYPE_TRANSCODE_UPDATED,
                           update_seq_no);
    }

    return XSTATUS_OK;
}

