/****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm_pcdb_cbs.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the definitions of the callbacks registered
*                      with PCDB, to notify its status and search status
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607 -e602*/

#include "ucos.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "type.h"
#include "apitype.h"
#include "ums_srs_dm_cbs.h"
#include "ums_srs_dm.h"
#include "upnp_mgr.h"
/*For Debug*/
#include "coredbg.h"
#include "apixdbg.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607 +e602*/

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

extern OS_EVENT *f_ums_srs_dm_pcdb_sync_sem;
extern OS_EVENT *f_pcdb_engine_sync_sem;
extern PCDB_SESSION_HANDLE f_pcdb_monitor_session_hndl;

/*******************************************************************************
 *  Function Name : CheckforBookingStatusandUpdateUMS
 *  Description   : Checks for booking status/operation from Engine and also
 *                  updates UMS about the bookings
 *  Parameters    : [in] session_handle => PCDB session handle for monitoring
 *                  [in] update_seq_no => PCDB Update sequence number
 *                  [in] prog_id_list => program id list received from PCDB wrt to
 *                                       sequence number.
 *                  [in] num_prg_ids => Number of program ids passed in prog_id_list
 *                  [in] event_type => PCDB event type for which the batch update
 *                                     notification is received.
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static STATUS CheckforBookingStatusandUpdateUMS(PCDB_SESSION_HANDLE session_handle,
                                              PCDB_UPDATE_SEQ_NO update_seq_no,
                                              ULONG *prog_id_list,USHORT num_prg_ids,PCDB_EVENT_TYPE event_type)
{
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = NULL;
    STATUS status = NOT_OK;

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Entry. Event Type: %d",event_type));

    status = UMS_SRS_DM_GetFreeListHandle(&list_handle);
    if((status == OK)&&(list_handle != NULL))
    {
        /* populate the update info will be used by UMS */
        list_handle->object_ids = prog_id_list;
        list_handle->total_num_of_results = num_prg_ids;
        list_handle->pcdb_session_handle = session_handle;
        list_handle->list_from_pcdb_notification = TRUE;
        switch(event_type)
        {
            /* An EVENT is booked for record/reminder */
            case PCDB_EVENT_TYPE_ADDED:
            {
                list_handle->list_type = PCDB_ADDED_EVENT_LIST;

                UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Event added in PCDB"));
                UMS_CAT_BookingsInserted((UMS_CAT_LIST_HANDLE)list_handle,list_handle->total_num_of_results);
                break;
            }
            /* A booking deleted */
            case PCDB_EVENT_TYPE_DELETED:
            {
                list_handle->list_type = PCDB_DELETED_EVENT_LIST;
                UMS_CAT_BookingsDeleted((UMS_CAT_LIST_HANDLE)list_handle,list_handle->total_num_of_results);
                break;
            }
            /* A property of the booking is modified */
            case PCDB_EVENT_TYPE_UPDATED:
            {
                list_handle->list_type = PCDB_UPDATED_EVENT_LIST;
                UMS_CAT_BookingsModified((UMS_CAT_LIST_HANDLE)list_handle,list_handle->total_num_of_results);
                break;
            }
            default:
                break;
        }
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Free List handle not found"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : UMS_SRS_PCDBDbStatusCB
 *  Description   : Function processes PCDB DB status notification
 *  Parameters    : [in] db_status => PCDB database status

 *  Changes       : None
 *  Returns       : XSTATUS_ERROR => If notification processing failed
 *                : XSTATUS_OK => success
 ******************************************************************************/
XSTATUS UMS_SRS_PCDBDbStatusCB(PCDB_DB_STATUS db_status)
{
    XSTATUS status = XSTATUS_OK;

    switch(db_status)
    {
        case PCDB_DB_STATUS_REBUILDING_DB:
            StopPCDBMonitorSessionForSRS();
            break;
        case PCDB_DB_STATUS_POPULATED_LIVE_DB:
        case PCDB_DB_STATUS_POPULATED_PVR_DB:
            (void)StartPCDBMonitorSessionForSRS();
            break;
        case PCDB_DB_STATUS_POPULATING_LIVE_DB:
        case PCDB_DB_STATUS_POPULATING_PVR_DB:
            break;
        case PCDB_DB_STATUS_UNDEF:
        case PCDB_DB_STATUS_LAST_VALUE:
        default:
            status = XSTATUS_ERROR;
            break;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : UMS_SRS_PCDBNotifyUpdateCB
 *  Description   : Function processes PCDB Update notification
 *  Parameters    : [in] session_handle => pcdb session handle
                    [in] event => pcdb event
                    [in] user_data => user_data of pcdb

 *  Changes       : None
 *  Returns       : XSTATUS_ERROR => If notification processing failed
 *                : XSTATUS_OK => success
 ******************************************************************************/
XSTATUS UMS_SRS_PCDBNotifyUpdateCB(PCDB_SESSION_HANDLE session_handle,PCDB_NOTIFY_EVENT event,
                                   PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS status = XSTATUS_OK;

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UMS_SRS_PCDBNotifyUpdateCB",
                                    "Updates are now handled thorugh Batch Update"));
    return status;
}

/*******************************************************************************
 *  Function Name : UMS_SRS_PCDBBatchUpdateCB
 *  Description   : Function processes PCDB Update notification
 *  Parameters    : [in] session_handle => pcdb session handle
                    [in] event => pcdb event
                    [in] user_data => user_data of pcdb

 *  Changes       : None
 *  Returns       : XSTATUS_ERROR => If notification processing failed
 *                : XSTATUS_OK => success
 ******************************************************************************/
XSTATUS UMS_SRS_PCDBBatchUpdateCB(PCDB_SESSION_HANDLE session_handle,PCDB_UPDATE_SEQ_NO update_seq_no)
{
    XSTATUS pcdb_status = XSTATUS_ERROR;
    STATUS status = NOT_OK;
    PCDB_RETRIEVE_COUNT count_req;
    PCDB_RETRIEVE_RESULT result_req;
    PCDB_RESULT_SYSTEM_DLIST pcdb_object_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t object_node;
    USHORT prg_id_idx = 0;
    UBYTE pcdb_ud_type_idx = 0;
    USHORT num_prg_ids = 0;
    ULONG *prog_id_list = NULL;
    PCDB_RESULT_LIST_DATA *object_node_data = NULL;
    PCDB_EVENT_TYPE ud_event_types[] = {PCDB_EVENT_TYPE_ADDED,PCDB_EVENT_TYPE_DELETED,PCDB_EVENT_TYPE_UPDATED};
    UBYTE num_ud_event_types = (sizeof(ud_event_types)/sizeof(PCDB_EVENT_TYPE));

    UMS_SRS_DM_FUNC_ENTRY();

    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UMS_SRS_PCDBBatchUpdateCB","session_handle = %u",
                                                        session_handle));
    if(session_handle == f_pcdb_monitor_session_hndl)
    {
        for(;pcdb_ud_type_idx < num_ud_event_types;pcdb_ud_type_idx++,prog_id_list = NULL)
        {
            count_req.retrieve_data.update_data.event_type = ud_event_types[pcdb_ud_type_idx];
            count_req.retrieve_data.update_data.result_type = PCDB_RESULT_TYPE_PROGRAM_ID;
            count_req.retrieve_data.update_data.sequence_number = update_seq_no;

            pcdb_status = PCDB_GetResultCount(session_handle,count_req,&num_prg_ids);
            if((pcdb_status == XSTATUS_OK) && (num_prg_ids > 0))
            {
                prog_id_list = (ULONG *)UPNP_MGR_MemoryAllocate(sizeof(ULONG) * num_prg_ids);
            }

            if(prog_id_list != NULL)
            {
                result_req.num_elems = num_prg_ids;
                result_req.retrivel_index = 0;
                result_req.retrieve_data.update_data = count_req.retrieve_data.update_data;

                pcdb_status = PCDB_GetResultList(session_handle,result_req,&pcdb_object_list);
                if((pcdb_status == XSTATUS_OK) && (pcdb_object_list != NULL))
                {
                    object_node = SYSTEMUTIL_DLIST_First(pcdb_object_list);
                    for(prg_id_idx = 0;((prg_id_idx < num_prg_ids)&&(object_node != NULL));prg_id_idx++)
                    {
                        object_node_data = (PCDB_RESULT_LIST_DATA *)SYSTEMUTIL_DLIST_NodeGet(object_node);
                        if(object_node_data != NULL)
                        {
                            prog_id_list[prg_id_idx] = object_node_data->list_data.prog_id;
                        }
                        object_node = SYSTEMUTIL_DLIST_Next(pcdb_object_list,object_node);
                    }
                    PCDB_ResultList_Free(pcdb_object_list);
                    pcdb_object_list = NULL;
                }

                if(pcdb_status == XSTATUS_OK)
                {
                    status = CheckforBookingStatusandUpdateUMS(session_handle,update_seq_no,prog_id_list,
                                                               num_prg_ids,ud_event_types[pcdb_ud_type_idx]);
                }

                if(status != OK)
                {
                    UPNP_MGR_MemoryFree(prog_id_list);
                }
            }
        }
    }

    UMS_SRS_DM_FUNC_EXIT(pcdb_status);
    return pcdb_status;
}

/*******************************************************************************
 *  Function Name : UMS_SRS_PCDBSearchStatusCB
 *  Description   : Function processes PCDB Search status notification
 *  Parameters    : [in] session_handle => pcdb session handle
                    [in] search_status => search_status of search request
                    [in] num_results => number of results matches search request
                    [in] user_data => user_data of pcdb

 *  Changes       : None
 *  Returns       : XSTATUS_ERROR => If notification processing failed
 *                : XSTATUS_OK => success
 ******************************************************************************/
XSTATUS UMS_SRS_PCDBSearchStatusCB(PCDB_SESSION_HANDLE session_handle,PCDB_SEARCH_STATUS search_status,
                                   XULONG num_results,PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS pcdb_status = XSTATUS_OK;
    UMS_SRS_DM_PCDB_SEARCH_INFO *search_info = (UMS_SRS_DM_PCDB_SEARCH_INFO *)user_data;

    UMS_SRS_DM_FUNC_ENTRY();
    UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
                                      "session_handle = %u , search_status = %u num_results = %u",
                                      session_handle, search_status, num_results));

    if(search_info != NULL)
    {
        if(search_info->search_handle == session_handle)
        {
            /*check the search status*/
            switch(search_status)
            {
                case PCDB_SEARCH_STATUS_COMPLETED:
                    /*lint -e616*/
                case PCDB_SEARCH_STATUS_PARTIAL:
                {
                    search_info->actual_num_results = num_results;
                    /*fall_through*/
                }
                case PCDB_SEARCH_STATUS_INTERRUPTED:
                    /*lint -e616*/
                case PCDB_SEARCH_STATUS_FAILED:
                {
                    search_info->search_status = search_status;
                    OSSemPost(f_ums_srs_dm_pcdb_sync_sem);
                    break;
                }
                case PCDB_SEARCH_STATUS_CLOSED:
                    /*lint -e616*/
                case PCDB_SEARCH_STATUS_INITIATED:
                {
                   /*Search is initiated. Nothing to do here as we are waiting for search completion*/
                    break;
                }
                default:
                {
                    pcdb_status = XSTATUS_ERROR;
                    search_info->search_status = PCDB_SEARCH_STATUS_FAILED;
                    /*Search status is invalid,Post the sem on which the UMS callback is pending.*/
                    OSSemPost(f_ums_srs_dm_pcdb_sync_sem);
                    break;
                }
            }
        }
    }
    UMS_SRS_DM_FUNC_EXIT(pcdb_status);
    return pcdb_status;
}


XSTATUS UMS_SRS_PCDBStopSearchCB (PCDB_SESSION_HANDLE session_handle,PCDB_SEARCH_STATUS search_status,
                                  PCDB_CLIENT_USER_DATA user_data)
{
    UMS_SRS_DM_FUNC_ENTRY();
    UMS_SRS_DM_FUNC_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}

