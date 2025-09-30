/******************************************************************************
*           Copyright (c) 2006       : CISCO
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PVRNvSyn
*  Task/Module Name    :  Synchronization with NVRAM
*  File Name           :  pvrnvrsyn.c
*  Author              :
*  Originated          :
*
*  Description         :  Books all events with PVR which were booked during LIVE Mode
*******************************************************************************/

/* Std includes */
#include "type.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"
#include "content_util.h"

/* API includes */
#include "sqlite3.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

/* Nvram */
/*lint -e322 -e7 */
#include "memcfg.h"
/*lint +e322 +e7 */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dp_api.h"
/* Service includes */
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "pvrnvctlg.h"
#include "dvrctlg.h"
#include "pvrwrap_ctlg.h"

#define NO_OF_FIND_BY_REF_PROP                  (3) /*Serv Ref, Prog ID, Time*/
#define PVR_PRIORITY                            (5)
#define SYNOPSIS_MAX_SIZE                       (255)

typedef enum
_COPY_DIRECTION
{
    COPY_FROM_PVR_TO_NVRAM,
    COPY_FROM_NVRAM_TO_PVR
} COPY_DIRECTION;

/***************************************/
/* external function decleration-start   */
/***************************************/

SYSTEM_STATUS PVRNVSYN_PlannerDBWithNVRAM(void);

/***************************************/
/* static function decleration-start   */
/***************************************/
static SYSTEM_STATUS AddEventPlannerDBFromNVRAM(_in_ COPY_DIRECTION direction,
                                                _in_out_ DBP_CONTENT_ELEMENT *update_content,
                                                _in_ NVRAM_BOOKED_PROGRAM *booked,
                                                _in_ USHORT nvram_index);

static BOOLEAN CompareDVBEventRef(_in_ DVB_EVENT_REF *first_evt_ref, _in_ DVB_EVENT_REF *second_ev_ref);

/***************************************/
/* external function definitions-start */
/***************************************/

/*********************************************************************
 * Function: PVRNVSYN_PlannerDBWithNVRAM
 *
 * Description:  Books all events with PVR which were booked during LIVE Mode
 * Parameters:
 *********************************************************************/
SYSTEM_STATUS PVRNVSYN_PlannerDBWithNVRAM(void)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP pvr_prop_id[NO_OF_FIND_BY_REF_PROP] =  {
                                                                EMD_PLANNER_PROP_PROGRAMID,
                                                                EMD_PLANNER_PROP_EVENT_START_TIME,
                                                                EMD_PLANNER_PROP_EVENT_REF
                                                            };

    DBP_CONTENT_PROPERTY update_prop[PVR_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    NVRAM_BOOKED_PROGRAM booked = {0};
    NDS_TIME nds_evt_start_time = {0};
    ULONG offset = 0;
    ULONG indx = 0;
    ULONG total_rem_events = 0;
    ULONG start_time = 0;
    UBYTE filter_stmt[PVR_QUERY_SIZE_128] = {0};
    STATUS status = ERROR;
    USHORT nvram_index = 0;
    USHORT pvr_index = 0;
    BOOLEAN is_event_exist = FALSE;
    ULONG   final_nvram_list_cnt = 0;
    USHORT  final_nvram_list_nvram_slot[EPGE_NV_NUM_ALLOWED_BOOKINGS] = {0};
    DBP_CONTENT_ELEMENT     content_element_temp = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property_temp = INITIALIZE_DBP_CONTENT_PROPERTY;
    BOOLEAN is_refresh_list = FALSE;

    /* Dynamically allocated properties */
    DBP_CONTENT_RES_PROP_VALUE  *ppvr_result_prop = NULL;
    ULONG           *evt_start_time = NULL;
    ULONG           *pvr_prog_ids = NULL;
    DVB_EVENT_REF   *event_ref = NULL;
    DVB_EVENT_REF   *final_nvram_list_event_ref = NULL;
    ULONG           *final_nvram_list_start_time = NULL;
    DP_DELETE_CONTENT_REQ_PARAM del_req_param = INITIALIZE_DP_DELETE_CONTENT_REQ_PARAM;

    PVR_DECLARE_FUNCTION("PVRNVSYN_PlannerDBWithNVRAM");
    PVR_LOG_FN_ENTRY();

    do
    {
        final_nvram_list_start_time = DP_Malloc(EPGE_NV_NUM_ALLOWED_BOOKINGS * sizeof(ULONG));

        if (NULL == final_nvram_list_start_time)
        {
            PVR_LOG_INFO1(( "PVRNVSYN_PlannerDBWithNVRAM: final_nvram_list_start_time Alloc Failed Size[%d]",
                (EPGE_NV_NUM_ALLOWED_BOOKINGS * sizeof(ULONG))));

            break;
        }

        memset(final_nvram_list_start_time, 0, (EPGE_NV_NUM_ALLOWED_BOOKINGS * sizeof(ULONG)));

        /* Alloc - Event Ref */
        final_nvram_list_event_ref = DP_Malloc(EPGE_NV_NUM_ALLOWED_BOOKINGS * sizeof(DVB_EVENT_REF));

        if (NULL == final_nvram_list_event_ref)
        {
            PVR_LOG_INFO1(( "PVRNVSYN_PlannerDBWithNVRAM: final_nvram_list_event_ref Alloc Failed Size[%d]",
                (EPGE_NV_NUM_ALLOWED_BOOKINGS * sizeof(DVB_EVENT_REF))));
            break;
        }

        memset(final_nvram_list_event_ref, 0, (EPGE_NV_NUM_ALLOWED_BOOKINGS * sizeof(DVB_EVENT_REF)));

        /* Cleanup NVRAM entries first, even though db don't have any reminder entries */
        for (nvram_index = 0; nvram_index < EPGE_NV_NUM_ALLOWED_BOOKINGS; nvram_index++)
        {
            PVRNVCTLG_InitializeBookedProgramData((void *)&booked);
            status = STORAGE_API_GetBookedProgram(&booked, nvram_index);
            if ((status == OK) &&
                (NVRAM_ILLEGAL_PROG_HANDLE != booked.prog_handle))
            {
                nds_evt_start_time.mjd = booked.start_date;
                nds_evt_start_time.mutc = booked.start_time;
                /* Invalid entry in NVRAM */
                if ((FALSE == booked.commited) || DPUTIL_IsEventExpired(&nds_evt_start_time, (booked.duration * 1000)))
                {
                    PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM : deleting evt_ref[%d,%d,%d,%d] commit[%d]",
                        booked.event_ref.event_id,
                        booked.event_ref.service_id,
                        booked.event_ref.transport_stream_id,
                        booked.event_ref.original_network_id,
                        booked.commited));
                    PVRNVCTLG_InitializeBookedProgramData((void *)&booked);
                    status |= STORAGE_API_PutBookedProgram(&booked, nvram_index);
                    PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM : status[%d] commit[%d]",
                        status, booked.commited));
                }
                /* Valid entry in NVRAM - store data for further looping */
                else
                {
                    APINdsTimeToAnsiTimeType((const NDS_TIME *)&nds_evt_start_time, &start_time);
                    final_nvram_list_nvram_slot[final_nvram_list_cnt] = nvram_index;
                    final_nvram_list_start_time[final_nvram_list_cnt] = start_time;
                    final_nvram_list_event_ref[final_nvram_list_cnt] = booked.event_ref;
                    final_nvram_list_cnt++;
                    PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM : finalized evt_ref[%d,%d,%d,%d] commit[%d]",
                        booked.event_ref.event_id,
                        booked.event_ref.service_id,
                        booked.event_ref.transport_stream_id,
                        booked.event_ref.original_network_id,
                        booked.commited));
                }
            }
        }

        /* Link the properties */
        content_element.content_property = &update_prop[0];

/* For Zapper case directly write into DB */
#if IS_DVRLITE
        /* Get number of remainder events in PVR */
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_REMIND,
            TRUE, content_element.num_of_properties);

        sstatus = DBP_GetContentCount(&content_element, &total_rem_events);

        PVR_LOG_INFO1((" PVRNVSYN_PlannerDBWithNVRAM: sstatus =0x%x total_rem_events = %d",
            sstatus, total_rem_events));
        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            break;
        }

        if (total_rem_events > 0)
        {
            /* Alloc - memory resource for content */
            ppvr_result_prop =
                    DP_Malloc(total_rem_events * sizeof(DBP_CONTENT_RES_PROP_VALUE) * NO_OF_FIND_BY_REF_PROP);

            if (NULL == ppvr_result_prop)
            {
                PVR_LOG_INFO1(( "PVRNVSYN_PlannerDBWithNVRAM: Alloc Failed Size[%d]",
                    (sizeof(DBP_CONTENT_RES_PROP_VALUE) * NO_OF_FIND_BY_REF_PROP * total_rem_events)));

                break;
            }

            memset(ppvr_result_prop, 0, (total_rem_events * sizeof(DBP_CONTENT_RES_PROP_VALUE) * NO_OF_FIND_BY_REF_PROP));

            /* Alloc - Prog id */
            pvr_prog_ids = DP_Malloc(total_rem_events * sizeof(ULONG));

            if (NULL == pvr_prog_ids)
            {
                PVR_LOG_INFO1(( "PVRNVSYN_PlannerDBWithNVRAM: Alloc Failed Size[%d]",
                    (total_rem_events * sizeof(ULONG))));

                break;
            }

            memset(pvr_prog_ids, 0, (total_rem_events * sizeof(ULONG)));

            /* Alloc - Time */
            evt_start_time = DP_Malloc(total_rem_events * sizeof(ULONG));

            if (NULL == evt_start_time)
            {
                PVR_LOG_INFO1(( "PVRNVSYN_PlannerDBWithNVRAM: Alloc Failed Size[%d]",
                    (total_rem_events * sizeof(ULONG))));

                break;
            }

            memset(evt_start_time, 0, (total_rem_events * sizeof(ULONG)));

            /* Alloc - Event Ref */
            event_ref = DP_Malloc(total_rem_events * sizeof(DVB_EVENT_REF));

            if (NULL == event_ref)
            {
                PVR_LOG_INFO1(( "PVRNVSYN_PlannerDBWithNVRAM: Alloc Failed Size[%d]",
                    (total_rem_events * sizeof(DVB_EVENT_REF))));
                break;
            }

            memset(event_ref,0, (total_rem_events * sizeof(DVB_EVENT_REF)));

            /* Assign properties memory */
            for (indx = 0; indx < total_rem_events; indx++)
            {
                DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                    &pvr_prog_ids[indx],
                    offset);

                DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                    &evt_start_time[indx],
                    offset);

                DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                    &event_ref[indx],
                    sizeof(DVB_EVENT_REF),
                    offset);
                PVR_LOG_INFO2(("[PvrnvSync] ppvr_result_prop[%p, %p, %p]",
                                     ppvr_result_prop[offset-3].integer_value,
                                     ppvr_result_prop[offset-2].integer_value,
                                     ppvr_result_prop[offset-1].priv_value.priv_value));
            }

            /* Initialize the request properties */
            content_request.content_req_prop.num_props = sizeof(pvr_prop_id)/sizeof(EMD_PLANNER_PROP);
            content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

            /* Initialize the filter properties */
            DBP_FormatContentQuery(&content_element, &filter_stmt[0]);
            content_request.filter_str = &filter_stmt[0];

            /* Sort as NONE and Index to begin with as Zero. */
            content_request.num_of_req_results = total_rem_events;

            content_result.content_res_props = &ppvr_result_prop[0];
            sstatus = DBP_GetContent(&content_request, &content_result);

            PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM: Unexpected Results missing sstatus[0x%x] request[%d] result[%d]",
                sstatus, total_rem_events, content_result.num_of_results_filled));

            /* For safety, let us not believe what get count had given, rather use final result count */
            total_rem_events = content_result.num_of_results_filled;
            for (indx = 0; indx < total_rem_events; indx++)
            {
                PVR_LOG_INFO2(("[PvrnvSync] prog_id: %u, st_time: %u, event_ref[%d,%d,%d,%d]",
                                     pvr_prog_ids[indx],
                                     evt_start_time[indx],
                                     event_ref[indx].event_id,
                                     event_ref[indx].service_id,
                                     event_ref[indx].transport_stream_id,
                                     event_ref[indx].original_network_id));
            }

            /*
             * Delete the Obsoletes from PVR
             * Iterate through all remind bookings present in PVR and delete them if not found in NVRAM
             * This will be done if any reminder bookings were deleted while PVR was not present
             * Sync from NVRAM to PVR is analyzed and vice versa is not required/handled
             */

            /* If the event is not found in NVRAM, delete */
            for (pvr_index = 0; pvr_index < total_rem_events; pvr_index++)
            {
                PVR_LOG_INFO2(("[PvrnvSync] comparing prog_id: %u, st_time: %u, event_ref[%d,%d,%d,%d]",
                                     pvr_prog_ids[pvr_index],
                                     evt_start_time[pvr_index],
                                     event_ref[pvr_index].event_id,
                                     event_ref[pvr_index].service_id,
                                     event_ref[pvr_index].transport_stream_id,
                                     event_ref[pvr_index].original_network_id));
                is_event_exist = FALSE;
                for (nvram_index = 0; nvram_index < final_nvram_list_cnt; nvram_index++)
                {
                    if ((final_nvram_list_start_time[nvram_index] == evt_start_time[pvr_index])
                        && (TRUE == CompareDVBEventRef(&event_ref[pvr_index], &(final_nvram_list_event_ref[nvram_index]))))
                    {
                        is_event_exist = TRUE;
                        break;
                    }
                }

                if (FALSE == is_event_exist)
                {
                    PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM delete prog_id[%d]", pvr_prog_ids[pvr_index]));
                    is_refresh_list = TRUE;
                    content_element_temp.num_of_properties = 0;
                    content_element_temp.content_property = &content_property_temp;
                    DBP_UPDATE_INT_CONTENT_PROP(content_element_temp.content_property,
                                                EMD_PLANNER_PROP_PROGRAMID,
                                                pvr_prog_ids[pvr_index],
                                                content_element_temp.num_of_properties);
                    del_req_param.db_type = PVRDB_DB_TYPE_PLANNER;
                    del_req_param.dp_content_element = &content_element_temp;
                    PVR_WRAP_CTLG_DeleteEvent(&del_req_param, CATALOG_SOURCE_CATALOG);
                    sstatus = DBP_DeleteDVRContent(&content_element_temp, NULL);
                }
            }

            /* remove deleted content from the PVR list */
            if (TRUE == is_refresh_list)
            {
                content_request.num_of_req_results = total_rem_events;
                content_result.num_of_results_filled = 0;

                /* Refresh the list using existing alloc memory */
                sstatus = DBP_GetContent(&content_request, &content_result);

                total_rem_events = content_result.num_of_results_filled;

                if ((!SYSTEM_STATUS_IS_OK(sstatus)))
                {
                    PVR_LOG_FATAL(("PVRNVSYN_PlannerDBWithNVRAM Unexpected Results missing sstatus[0x%x] request[%d] result[%d]",
                        sstatus, total_rem_events, content_result.num_of_results_filled));
                    break;
                }
                else
                {
                    PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM after refreshing"));
                    for (indx = 0; indx < total_rem_events; indx++)
                    {
                        PVR_LOG_INFO2(("[PvrnvSync] prog_id: %u, st_time: %u, event_ref[%d,%d,%d,%d]",
                                             pvr_prog_ids[indx],
                                             evt_start_time[indx],
                                             event_ref[indx].event_id,
                                             event_ref[indx].service_id,
                                             event_ref[indx].transport_stream_id,
                                             event_ref[indx].original_network_id));
                    }
                }
            }
        }
#endif

        PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM: sstatus[%lu] total_rem_events[%d] final_nvram_list_cnt[%d] Max_booking[%d]",
            sstatus, total_rem_events, final_nvram_list_cnt, EPGE_NV_NUM_ALLOWED_BOOKINGS));

        /*
         * Add the new to XTV
         * Iterate through all bookings present in NVRAM and book them with PVR in case not present
         */
        for (nvram_index = 0; nvram_index < final_nvram_list_cnt; nvram_index++)
        {
            is_event_exist = FALSE;
            /* Search event in PVR */
            for (pvr_index = 0; pvr_index < total_rem_events; pvr_index++)
            {
                if ((final_nvram_list_start_time[nvram_index] == evt_start_time[pvr_index]) &&
                    (TRUE == CompareDVBEventRef(&event_ref[pvr_index],
                        &(final_nvram_list_event_ref[nvram_index]))))
                {
                    is_event_exist = TRUE;
                    break;
                }
            }

            /* If the event is not found in PVR, add it to PVR */
            if (FALSE == is_event_exist)
            {
                PVRNVCTLG_InitializeBookedProgramData((void *)&booked);
                status = STORAGE_API_GetBookedProgram(&booked, final_nvram_list_nvram_slot[nvram_index]);
                PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM : status[%d] nvram_index[%d] booked.prog_handle[%u] booked.event_name[%s]",
                    status, nvram_index, booked.prog_handle, booked.event_name));
                PVR_LOG_INFO2(("[PvrnvSync] Adding st_date: %u st_time: %u, event_ref[%d,%d,%d,%d]",
                                     booked.start_date,
                                     booked.start_time,
                                     booked.event_ref.event_id,
                                     booked.event_ref.service_id,
                                     booked.event_ref.transport_stream_id,
                                     booked.event_ref.original_network_id));

                content_element.num_of_properties = 0;
                sstatus = AddEventPlannerDBFromNVRAM(COPY_FROM_NVRAM_TO_PVR,
                            &content_element,
                            &booked,
                            final_nvram_list_nvram_slot[nvram_index]);
            }
        }
    } while (FALSE);

    if (ppvr_result_prop)
        DP_Free(ppvr_result_prop);

    if (pvr_prog_ids)
        DP_Free(pvr_prog_ids);

    if (evt_start_time)
        DP_Free(evt_start_time);

    if (event_ref)
        DP_Free(event_ref);

    if (final_nvram_list_start_time)
        DP_Free(final_nvram_list_start_time);

    if (final_nvram_list_event_ref)
        DP_Free(final_nvram_list_event_ref);

    PVR_LOG_FN_EXIT (sstatus);

    PVR_LOG_INFO1(("PVRNVSYN_PlannerDBWithNVRAM : sstatus[%lu]", sstatus));

    return sstatus;
}

/************** Book event with XTV **************/
static SYSTEM_STATUS AddEventPlannerDBFromNVRAM(_in_ COPY_DIRECTION direction,
                                                _in_out_ DBP_CONTENT_ELEMENT *update_content,
                                                _in_ NVRAM_BOOKED_PROGRAM *booked,
                                                _in_ USHORT nvram_index)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_PROPERTY *update_prop = NULL;
    NDS_TIME nds_evt_start_time = {0};
    ULONG *indx = NULL;
    ULONG size = 0;
    ULONG start_time = 0;
    USHORT ext_size = 0;
    UBYTE channel_name[MAX_DVB_TITLE + 1] = {0};
    ULONG program_id = DBP_INVALID_PROGRAM_ID;
    ULONG ul_data = 0;
    UBYTE event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};
    UBYTE ca_serv_data[DBP_CA_SERV_DATA_LENGTH] = {0};
    XDATA xdata = {0};
    UBYTE instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    PVR_DECLARE_FUNCTION("PVRDB_Init");
    PVR_LOG_FN_ENTRY();

    update_prop = update_content->content_property;
    indx = &update_content->num_of_properties;

    if (direction == COPY_FROM_NVRAM_TO_PVR)
    {
        nds_evt_start_time.mjd = booked->start_date;
        nds_evt_start_time.mutc = booked->start_time;
        APINdsTimeToAnsiTimeType((const NDS_TIME *)&nds_evt_start_time,&start_time);

        /* Int */
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, CU_CONTENT_SOURCE_LOCAL, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_NVRAM_SLOT_NUM, nvram_index, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EVENT_START_TIME, start_time, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_DURATION, booked->duration*1000, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CHANNEL_NUMBER, booked->pseudo_ch, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_PARENTAL_RATING, booked->rating, *indx);
        /*Hard code it as it is the value in case of XTV interfaces*/
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY, PVR_PRIORITY, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CONTENT_FLAG, booked->content, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_BOOKING_TYPE,
           (booked->booking_flags == STORAGE_XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND) ? F_XBOOKING_TYPE_REMBOOK : F_XBOOKING_TYPE_EXPLICIT,
           *indx);

        if (booked->booking_status == BOOKED_PROGRAM_REMINDER_NOT_SENT)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMIND, *indx);
        }
        else if ((booked->booking_status == BOOKED_PROGRAM_REMINDER_SENT)||(booked->booking_status == BOOKED_PROGRAM_REMINDER_ACCEPTED))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMINDED, *indx);
        }


        /* If the reminder has been accepted, return TRUE else return FALSE */
        if(booked->booking_status == BOOKED_PROGRAM_REMINDER_ACCEPTED)
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_REMINDER_SHOWN, TRUE, *indx);
        }
        else if((booked->booking_status == BOOKED_PROGRAM_REMINDER_SENT)||(booked->booking_status == BOOKED_PROGRAM_REMINDER_NOT_SENT))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_REMINDER_SHOWN, FALSE, *indx);
        }

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_PURCHASE_TAG, booked->ppv_slot, *indx);

        /* BOOL */
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_SHOW, TRUE, *indx); /* DVRLite RB usecase */
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_RECORD, FALSE, *indx);
        /* Commenting below. Actual fix has to go in Add content, where intead of checking
            simply for this field existence, check what the property says TRUE / FALSE to
            determine the action */
/*        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_MANUAL_RECORD, FALSE, *indx);*/
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TEMP_BOOKED,
            ((booked->commited > 0) ? FALSE : TRUE), *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_CANCELLED,
            (booked->booking_status == BOOKED_ILLEGAL_BOOKING_STATUS) ? TRUE : FALSE, *indx);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_AUTO_TUNE, \
            (booked->booking_flags == STORAGE_XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ? TRUE : FALSE, *indx);

        if ((booked->booking_flags == STORAGE_XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
            (booked->booking_flags == STORAGE_XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
            (booked->booking_flags == STORAGE_XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_REMIND, TRUE, *indx);
        }
        else
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_STRATEGY_REMIND, FALSE, *indx);
        }

        sstatus = PVRNVCTLG_GetPropNumber(nvram_index, booked, EMD_PLANNER_PROP_GENRE, &ul_data);
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_GENRE, ul_data, *indx);
        }

        sstatus = PVRNVCTLG_GetPropNumber(nvram_index, booked, EMD_PLANNER_PROP_SUBGENRE, &ul_data);
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SUBGENRE, ul_data, *indx);
        }

        sstatus = PVRNVCTLG_GetPropNumber(nvram_index, booked, EMD_PLANNER_PROP_IS_CA_VIEWED, &ul_data);
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_CA_VIEWED, ul_data, *indx);
        }

        /* Priv data */
        DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_EVENT_REF, &booked->event_ref, sizeof(DVB_EVENT_REF), *indx);

        xdata.data = (XUCHAR *)&ca_serv_data;
        xdata.length = DBP_CA_SERV_DATA_LENGTH;
        sstatus = PVRNVCTLG_GetPropData(nvram_index, booked, EMD_PLANNER_PROP_CA_SERV_DATA, &xdata);
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            DBP_UPDATE_PRIV_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CA_SERV_DATA, xdata.data, xdata.length, *indx);
        }

        /* String */
        APIStrLen(booked->event_name, &ext_size);
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_TITLE, booked->event_name, ext_size, *indx);

        size = MAX_DVB_TITLE;
        sstatus = PVRNVCTLG_GetPropString(booked, EMD_PLANNER_PROP_CHANNEL_NAME, &size, (UBYTE *)&channel_name);
        if (SYSTEM_STATUS_IS_OK(sstatus) && ('\0' != channel_name[0]))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_CHANNEL_NAME, &channel_name, size, *indx);
        }

        /*
         * Sometimes during bootup, status other than XSTATUS_OK is recieved and
         * so is returned, which leaves parental rating missing. In order to fix
         * this problem we should pass XSTATUS_OK with pVal = 0
         */
        size = SYNOPSIS_MAX_SIZE;
        sstatus = PVRNVCTLG_GetPropString(booked, EMD_PLANNER_PROP_SYNOPSIS, &size, (UBYTE *)&event_synposis);
        if (SYSTEM_STATUS_IS_OK(sstatus) && ('\0' != event_synposis[0]))
        {
            DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_SYNOPSIS, &event_synposis, size, *indx);
        }

        sprintf(instance_id,"dvb://%hd.%hd.%hd;%hd",booked->event_ref.original_network_id,
                                                    booked->event_ref.transport_stream_id,
                                                    booked->event_ref.service_id,
                                                    booked->event_ref.event_id);
        size = strlen(instance_id);
        DBP_UPDATE_CHAR_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_INSTANCE_ID, &instance_id, size, *indx);

        /* TODO : YTI EMD_PLANNER_PROP_EXTENDED_INFO */

        sstatus = DBP_InsertDVRContent(update_content, 1, &program_id);

        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            sstatus = PVR_WRAP_CTLG_AddEvent(update_content, 1, &program_id, CATALOG_SOURCE_CATALOG);

            if (SYSTEM_STATUS_IS_OK(sstatus))
            {
                sstatus = DBP_FinishChangeProcess(program_id, TRUE);

                if (!SYSTEM_STATUS_IS_OK(sstatus))
                {
                    PVR_LOG_ERROR(("Failed to finish change process status 0x%x", sstatus));
                }
            }
            else
            {
                PVR_LOG_ERROR(("Failed to insert into XCatalog status 0x%x", sstatus));
            }
        }
        else
        {
            PVR_LOG_ERROR(("Failed to insert into PVR DB status 0x%x", sstatus));
        }

        /* Finish is processed by DBP */
    }

    PVR_LOG_FN_EXIT (sstatus);
    PVR_LOG_INFO1(("AddEventPlannerDBFromNVRAM : sstatus[%lu]", sstatus));
    return sstatus;
}

/* Event Compare between two DVB_EVENT_REF */
static BOOLEAN CompareDVBEventRef(_in_ DVB_EVENT_REF *first_evt_ref, _in_ DVB_EVENT_REF *second_ev_ref)
{
    BOOLEAN  ret = FALSE ;

    if ((first_evt_ref->original_network_id == second_ev_ref->original_network_id)  &&
        (first_evt_ref->transport_stream_id == second_ev_ref->transport_stream_id)  &&
        (first_evt_ref->service_id == second_ev_ref->service_id)                    &&
        (first_evt_ref->event_id == second_ev_ref->event_id))
    {
        ret = TRUE;
    }

    return ret;
}

