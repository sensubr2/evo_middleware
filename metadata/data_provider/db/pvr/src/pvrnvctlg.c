/******************************************************************************
*           Copyright (c) 2006       : CISCO
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  pvr zapper handling
*  Task/Module Name    :  Utility Module for NVRAM catalog access
*  File Name           :  pvrnvctlg.c
*  Author              :
*  Originated          :
*
*  Description         :  Interface to provide Utitlity for NVRAM Read/Write access
*                      :
*
*******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "ucos.h"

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

/* API includes */
#include "sqlite3.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

#include "apievent.h"
#include "dp_common.h"
#include "content_util.h"

/* Nvram Includes */
/*lint -e322 -e7 */
#include "memcfg.h"
/*lint +e322 +e7 */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "appmgr.h"
#include "appvod.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "blocked.h"
#include "biss.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "timebasedblock.h"
#include "pmm.h"

#include "clientdef.h"
#include "switchback.h"
#include "context.h"

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "dp_db_service.h"
#include "pkn_query.h"
#include "service_db_cfg.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "coretask.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "oob.h"
#include "cal_sienq.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"

#include "dbsadapter.h"
#include "service_internal.h"
#include "service_db.h"
#include "db_util.h"

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"

#include "service_util.h"
#include "service_query.h"
#include "blocked_query.h"
#include "favorite_query.h"
#include "dbutil.h"

/* For Logger */
#include "applog.h"

/* Nvram */

/* Internal Includes */
#include "dp_db_planner.h"
#include "pvr_internal.h"

#include "pvr_log.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvrqueryutil.h"
#include "pvrquery.h"
#include "pvrnvctlg.h"
#include "dp_db_util.h"

#define NUM_OF_UPDATE_PROPERTIES (1)

static SYSTEM_STATUS GetFreeNvramSlot(_out_ UBYTE  *nvram_slot_num);

static BOOLEAN SetPropNumber(_in_ NVRAM_BOOKED_PROGRAM *booked,
                             _in_ ULONG val,
                             _in_ EMD_PLANNER_PROP prop_id);

static BOOLEAN IsGetPropertySupported(_in_ EMD_PLANNER_PROP prop);

static BOOLEAN IsDataTypePropData(_in_ EMD_PLANNER_PROP prop);

static BOOLEAN IsValidPurchaseSlot(_in_ UBYTE ppv_slot);

static XSTATUS DeleteItem(_in_ ULONG prog_id, USHORT nvram_slot);

static SYSTEM_STATUS GetContentByProp(_in_ DBP_CHECK_REQUEST_RESULT *p_dbp_check_request_result,
                                      _in_ ULONG num_items,
                                      _in_ DBP_CONTENT_REQUEST *content_request,
                                      _out_ DBP_CONTENT_RESULT *content_result);

extern SYSTEM_STATUS PVRNVSYN_PlannerDBWithNVRAM(void);

static BOOLEAN IsNVRAMSetProperty(_in_ EMD_PLANNER_PROP prop_id);

static DBP_GetPriceString f_getPriceString = NULL;

static DBP_GetPriceValue f_getPriceValue = NULL;

static DBP_SrvcTypeFrmSrvcRef f_getServTypeFromServRef = NULL;

static DBP_StreamComponentTypeFrmSrvcRef f_compTypeFromServRef = NULL;

static DBP_StreamContentTypeFrmSrvcRef f_StreamContentTypeFromServRef = NULL;

static DBP_NvramReadService f_nvramGetData = NULL;

/******************************************************************************
 *  Function Name : GetFreeNvramSlot
 *****************************************************************************/
 /*!
 * @Brief          Finds a free NON-PPV NVRAM slot.
 *
 * @Params:        nvram_slot_num - out param, to fill nvram slot.
 *
 * @return:        API execution status.
 *
 *****************************************************************************/

static SYSTEM_STATUS GetFreeNvramSlot(_out_ UBYTE  *nvram_slot_num)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    STATUS                  booked_status = XSTATUS_ERROR;
    NVRAM_BOOKED_PROGRAM    booked_prog = {0};
    UBYTE                   nvram_slot_to_use = 0;

    PVR_DECLARE_FUNCTION("GetFreeNvramSlot");
    PVR_LOG_FN_ENTRY();

    if(nvram_slot_num != NULL)
    {
        *nvram_slot_num = NVRAM_ILLEGAL_SLOT_NUMBER;
        PVRNVCTLG_InitializeBookedProgramData((void *)&booked_prog);
        /*
        * Iterate through NON-PPV Slots and check if there is any free slot
        */
        for (nvram_slot_to_use = 0; nvram_slot_to_use < FIRST_NVRAM_PPV_SLOT; nvram_slot_to_use++)
        {
            booked_status = STORAGE_API_GetBookedProgram(&booked_prog,nvram_slot_to_use);
            PVR_LOG_INFO1(("GetFreeNvramSlot:f_nvramGetData :nvram_slot_to_use = %d booked_status = %d ",
                                                                        nvram_slot_to_use,booked_status));

            if((booked_prog.prog_handle == NVRAM_ILLEGAL_PROG_HANDLE) || (XSTATUS_OK != booked_status))
            {
                *nvram_slot_num = nvram_slot_to_use;
                status = DP_API_STATUS_OK;
                PVR_LOG_INFO1(("GetFreeNvramSlot : FREE SLOT FOUND : nvram_slot_to_use = %d ",nvram_slot_to_use));
                break;
            }
        }
    }

    PVR_LOG_INFO1(("GetFreeNvramSlot *nvram_slot_num = %d ",*nvram_slot_num));
    PVR_LOG_FN_EXIT(status);
    return (status);
}

/***************************************/
/* external function definitions-start */
/***************************************/

void PVRNVCTLG_Init(void)
{
    PVR_DECLARE_FUNCTION("PVRNVCTLG_Init");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVRNVCTLG_Init: Successful "));
    PVR_LOG_FN_EXIT (DP_API_STATUS_OK);
}

SYSTEM_STATUS DBP_RegisterGetPriceString(DBP_GetPriceString func)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_RegisterGetPriceString");
    PVR_LOG_FN_ENTRY();

    if (func != NULL)
    {
        f_getPriceString = func;
        sstatus = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_RegisterGetPriceValue(DBP_GetPriceValue func)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_RegisterGetPriceValue");
    PVR_LOG_FN_ENTRY();

    if (func != NULL)
    {
        f_getPriceValue = func;
        sstatus = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_RegisterGetServTypeFromServRef(DBP_SrvcTypeFrmSrvcRef registerFunc)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_RegisterGetServTypeFromServRef");
    PVR_LOG_FN_ENTRY();

    if (registerFunc != NULL)
    {
        f_getServTypeFromServRef = registerFunc;
        sstatus = DP_API_STATUS_OK;
#ifdef FEATURE_LIVE_DB_SUPPORT
        /* YTI Refer PSCLITE_RegisterGetServTypeFromServRef */
#endif
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_RegisterNvramReadServices(DBP_NvramReadService nvramGetFunction)
{

    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_RegisterNvramReadServices");
    PVR_LOG_FN_ENTRY();

    if(nvramGetFunction != NULL)
    {
        f_nvramGetData = nvramGetFunction;
        sstatus = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_RegisterGetStreamComponentType(DBP_StreamComponentTypeFrmSrvcRef ComponentTypeGetFunction)
{

    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_RegisterGetStreamComponentType");
    PVR_LOG_FN_ENTRY();

    if(ComponentTypeGetFunction != NULL)
    {
        f_compTypeFromServRef = ComponentTypeGetFunction;
        sstatus = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DBP_RegisterGetStreamContentType(DBP_StreamContentTypeFrmSrvcRef StreamContentTypeGetFunction)
{

    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_RegisterGetStreamContentType");
    PVR_LOG_FN_ENTRY();

    if(StreamContentTypeGetFunction != NULL)
    {
        f_StreamContentTypeFromServRef = StreamContentTypeGetFunction;
        sstatus = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

void PVRNVCTLG_SyncPlannerDBWithNVRAM(void *pl)
{
    PVR_DECLARE_FUNCTION("PVRNVCTLG_Init");
    PVR_LOG_FN_ENTRY();

    PVRNVSYN_PlannerDBWithNVRAM();

    PVR_LOG_INFO1(("PVRNVCTLG_Init: Successful "));
    PVR_LOG_FN_EXIT (DP_API_STATUS_OK);
}


SYSTEM_STATUS PVRNVCTLG_AddEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                          _in_ ULONG num_of_program_ids,
                                          _in_ ULONG *program_id,
                                          _in_ ULONG sources)
{
    SYSTEM_STATUS           sstatus = DP_API_STATUS_NOT_OK;
    ULONG                   count = 0;
    DVB_EVENT_REF           *event_ref = NULL;
    ULONG                   *integer_value = NULL;
    ULONG                   *event_duration = NULL;
    ULONG                   *event_start_time = NULL;
    UBYTE                   *event_title = NULL;
    NVRAM_BOOKED_PROGRAM    book_program = {0};
    NVRAM_BOOKED_PROGRAM    book_ppv_data= {0};
    NDS_TIME                nds_evt_time = {0};
    STATUS                  status = ERROR;
    UBYTE                   nvram_slot_num = NVRAM_ILLEGAL_SLOT_NUMBER;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[PVR_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    PVR_DECLARE_FUNCTION("PVRNVCTLG_AddEventToCatalog");
    PVR_LOG_FN_ENTRY();

    if (sources & CATALOG_SOURCE_NVRAM)
    {
        for (count = 0; count < num_of_program_ids; count++)
        {
            /*
             * Continue.. if it is not a reminder.
             */
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count],
                            EMD_PLANNER_PROP_STRATEGY_REMIND, (void **)&integer_value);

            if ( DP_API_STATUS_NOT_OK == sstatus || (NULL == integer_value))
            {
                PVR_LOG_INFO1(("PVRNVCTLG_AddEventToCatalog : , Not able to ger reminder strategy sstatus[%d]", sstatus));
                sstatus = DP_API_STATUS_OK;
                continue;
            }
            else if (*integer_value == FALSE)
            {
                PVR_LOG_INFO1(("PVRNVCTLG_AddEventToCatalog : Not a reminder, sstatus[%d], integer_value[%ld]",
                                                                                    sstatus, *integer_value));
               sstatus = DP_API_STATUS_OK;
               continue;
            }

            /*
             * Mandatory properties(event name, evt_ref, start_time, duration), if not exist continue....
             */

            event_ref = NULL;
            event_duration = NULL;
            event_start_time = NULL;
            event_title = NULL;

            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_EVENT_REF, (void **)&event_ref);
            sstatus |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_DURATION, (void **)&event_duration);
            sstatus |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_EVENT_START_TIME, (void **)&event_start_time);
            sstatus |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_TITLE, (void **)&(event_title));

            if (DP_API_STATUS_NOT_OK == sstatus ||
                (NULL == event_ref) ||
                (NULL == event_duration) ||
                (NULL == event_start_time) ||
                (NULL == event_title))
            {
                PVR_LOG_INFO1(("PVRNVCTLG_AddEventToCatalog: Couldn't find Mandatory params continu... sstatus[0X%x]",sstatus));
                continue;
            }

            /*
             * Find a free NVRAM Slot to add.
             */
            nvram_slot_num = NVRAM_ILLEGAL_SLOT_NUMBER;
            integer_value = NULL;
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_NVRAM_SLOT_NUM, (void **)&(integer_value));

            if (SYSTEM_STATUS_IS_OK(sstatus) || integer_value)
            {
                nvram_slot_num = *integer_value;
            }

            /*
             * If ppv_nvram_slot_num has a valid value (lies in slot numbers
             * booked for PPV events), then this is a ppv event and ppv_nvram_slot_num
             * contains the NVRAM slot number which AppEngine has alredy booked for this event
             */
            if (!((NVRAM_ILLEGAL_SLOT_NUMBER != nvram_slot_num) &&
                (nvram_slot_num >= FIRST_NVRAM_PPV_SLOT) &&
                ((nvram_slot_num - FIRST_NVRAM_PPV_SLOT) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)))
            {
                sstatus = GetFreeNvramSlot(&nvram_slot_num);
            }
            PVR_LOG_INFO1(("PCatalog AddItem status = 0X%x ppv_nvram_slot_num = %d ", sstatus, nvram_slot_num));

            if((DP_API_STATUS_NOT_OK == sstatus) || (NVRAM_ILLEGAL_SLOT_NUMBER == nvram_slot_num))
            {
                sstatus = DP_API_STATUS_MAX_LIMIT_REACHED;
                PVR_LOG_ERROR(("PVRNVCTLG_AddEventToCatalog : No Free Slot on NVRAM, sstatus[0X%x],nvram_slot_num[%d]"
                                                                   ,sstatus,nvram_slot_num));
                break;
            }

            sstatus = PVRNVCTLG_InitializeBookedProgramData((void *)&book_program);
            if(DP_API_STATUS_NOT_OK == sstatus)
            {
                PVR_LOG_ERROR(("PVRNVCTLG_AddEventToCatalog : ERROR initializing NVRAM_BOOKED_PROGRAM, sstatus[%d]"
                                                                                            ,nvram_slot_num));
                break;
            }

            if(nvram_slot_num >= FIRST_NVRAM_PPV_SLOT)
            {
                if (f_nvramGetData != NULL)
                {
                    sstatus = f_nvramGetData(&book_program, DBP_NV_DATA_ID_BOOKED_PROGRAM,
                                            nvram_slot_num, (void*)&book_ppv_data);
                    if (SYSTEM_STATUS_IS_OK(sstatus))
                    {
                        /*
                         * The Event has been already bought... so use that data.
                         * We need this for avoiding data to override the existing information.
                         */
                        book_program.currency_format_num = book_ppv_data.currency_format_num;
                        book_program.price_value = book_ppv_data.price_value;
                        memcpy(book_program.extra_data, book_ppv_data.extra_data, EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
                    }
                }
            }

            book_program.prog_handle = nvram_slot_num;
            book_program.event_ref = *event_ref;
            book_program.duration = (USHORT)(*event_duration / 1000);

            APIAnsiTimeTypeToNdsTime(event_start_time, &nds_evt_time);
            book_program.start_date = nds_evt_time.mjd;
            book_program.start_time = nds_evt_time.mutc;

            APIStrnCpy((UBYTE *)&(book_program.event_name), event_title, EPGE_NV_MAX_EVENT_NAME_SIZE);

            /*
             * Non mandatory properties, Update if exists....
             */
            integer_value = NULL;
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_CHANNEL_NUMBER,
                (void **)&(integer_value));

            if (SYSTEM_STATUS_IS_OK(sstatus) || integer_value)
            {
                book_program.pseudo_ch = *integer_value;
            }

            integer_value = NULL;
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_CONTENT_FLAG,
                (void **)&(integer_value));

            if (SYSTEM_STATUS_IS_OK(sstatus) || integer_value)
            {
                book_program.content = *integer_value;
            }

            integer_value = NULL;
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_PARENTAL_RATING,
                (void **)&(integer_value));

            if (SYSTEM_STATUS_IS_OK(sstatus) || integer_value)
            {
                book_program.rating = *integer_value;
            }

            integer_value = NULL;
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER,&update_content[count], EMD_PLANNER_PROP_PURCHASE_TAG, (void **)&(integer_value));
            if (SYSTEM_STATUS_IS_OK(sstatus) || integer_value)
            {
                book_program.ppv_slot = *integer_value;
            }

            book_program.commited = FALSE;
            book_program.booking_flags = STORAGE_XTV_BOOKING_TYPE_SCHEDULE_REMIND;
            book_program.booking_status = BOOKED_PROGRAM_REMINDER_NOT_SENT;

            status = STORAGE_API_PutBookedProgram((void *)&book_program, nvram_slot_num);
            if (OK == status)
            {
                PVR_LOG_INFO1(("PVRNVCTLG_AddEventToCatalog : Added in NVRAM status[0x%x] nvram_slot_num[%d]",
                    status, nvram_slot_num));

                /* Fill Filter properties */
                filter_content_element.content_property = &filter_prop[0];
                DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
                          *program_id, filter_content_element.num_of_properties);

                /* Fill the properties */
                DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_NVRAM_SLOT_NUM,
                    nvram_slot_num, update_content_element.num_of_properties);
                DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_XTV_EVENT_STATUS,
                    E_XEVENT_STAT_REMIND, update_content_element.num_of_properties);
                /* DVRLite RB usecase */
                DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_SHOW,
                    TRUE, update_content_element.num_of_properties);

                /* Link the properties */
                update_content_element.content_property = &update_prop[0];

                /* Update the content with the list of properties */
                sstatus = PVRQUERY_UpdateContent(&filter_content_element,
                    &update_content_element, 1);
            }
        }
    }
    else
    {
        PVR_LOG_ERROR(("PVRNVCTLG_AddEventToCatalog invoked for invalid source 0x%x", sources));
    }

    PVR_LOG_INFO1((" PVRNVCTLG_AddEventToCatalog sstatus = 0x%x ",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

/* PVR_WRAP_CTLG_DeleteItem intention is to delete only from xcatalog and other
    layers are not needed to take any action.
   This function will be only called for xcatalog item deletion */
SYSTEM_STATUS PVRNVCTLG_DeleteItemFromCatalog(_in_ ULONG prog_id)
{
    /* To avoid lint warning */
    prog_id = prog_id;
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRNVCTLG_DeleteEventFromCatalog(_in_ DP_DELETE_CONTENT_REQ_PARAM *req_param,
                                               _in_ ULONG sources)
{
    SYSTEM_STATUS               sstatus = DP_API_STATUS_OK;
    EMD_PLANNER_PROP            pvr_prop_id = EMD_PLANNER_PROP_NVRAM_SLOT_NUM;
    ULONG                       *program_id = NULL;
    ULONG                       nvram_slot_num = NVRAM_ILLEGAL_SLOT_NUMBER;
    USHORT                      no_of_properties = 1;
    DBP_CONTENT_ELEMENT         *dbp_content_element = NULL;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_DeleteEventFromCatalog");
    PVR_LOG_FN_ENTRY();

    if (CATALOG_SOURCE_NVRAM & sources)
    {
        if(req_param->db_type == PVRDB_DB_TYPE_PLANNER)
        {
            dbp_content_element = req_param->dp_content_element;
            sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_PLANNER, dbp_content_element, EMD_PLANNER_PROP_PROGRAMID, (void **)&program_id);

            if ((SYSTEM_STATUS_IS_OK(sstatus)) && (NULL != program_id) && (DBP_INVALID_PROGRAM_ID != *program_id))
            {
                sstatus = PVRQUERY_Util_GetNumberPropertiesFromProgID(*program_id,
                                                                      &pvr_prop_id,
                                                                      &nvram_slot_num,
                                                                      &no_of_properties,
                                                                      UPDATE_FROM_NVRAM);

                sstatus |= DeleteItem(*program_id, (USHORT)nvram_slot_num);
            }

            PVR_LOG_INFO1(("PVRNVCTLG_DeleteEventFromCatalog : status[0x%x] nvram_slot_num[%lu]",
                sstatus, nvram_slot_num));
        }
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS PVRNVCTLG_HandlePropertyUpdate(_in_ DBP_DB_TYPE db_type,
                                             _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                             _in_ DBP_CONTENT_ELEMENT *update_content_element)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    NVRAM_BOOKED_PROGRAM booked = {0};
    ULONG *prog_id = NULL;
    USHORT indx = 0;
    STATUS status = ERROR;
    BOOLEAN is_updated = FALSE;
    ULONG num_items = 1;
    DBP_CHECK_REQUEST dbp_check_request = {0};
    DBP_CHECK_REQUEST_RESULT p_dbp_check_request_result = {0};

    PVR_DECLARE_FUNCTION("PVRNVCTLG_HandlePropertyUpdate");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* Check any property required to update */
        for (indx = 0; indx < update_content_element->num_of_properties; indx++)
        {
            if (IsNVRAMSetProperty(
                    update_content_element->content_property[indx].pvr_property_id))
            {
                PVR_LOG_INFO2(("NVRAM property [%d]",
                    update_content_element->content_property[indx].pvr_property_id));
                break;
            }
        }

        /* Break if No NVRAM properties for this array of item */
        if (indx == update_content_element->num_of_properties)
        {
            PVR_LOG_INFO2(("No dynamic property required"));
            break;
        }

        sstatus = PVRQUERY_GetContentPropValue(db_type,filter_content_element, EMD_PLANNER_PROP_PROGRAMID, (void **)&prog_id);

        if (!(SYSTEM_STATUS_IS_OK(sstatus) && (NULL != prog_id) && (DBP_INVALID_PROGRAM_ID != *prog_id)))
        {
            PVR_LOG_ERROR(("PVRNVCTLG_HandlePropertyUpdate: Failed to get Prog ID"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        p_dbp_check_request_result.is_reminder = FALSE;
        p_dbp_check_request_result.is_reminder_in_ram = FALSE;
        p_dbp_check_request_result.nvram_slot = DBP_ILLEGAL_NVRAM_SLOT;
        p_dbp_check_request_result.prog_id = DBP_INVALID_PROGRAM_ID;
        dbp_check_request.type = DBP_CHECK_REQUEST_TYPE_CONTENT_ELEMENT;
        dbp_check_request.data.content_element = filter_content_element;
        PVRQUERY_CheckRequestEventType(&dbp_check_request,
                                        &p_dbp_check_request_result,
                                        &num_items);


        if ((p_dbp_check_request_result.is_reminder != TRUE) || (DBP_ILLEGAL_NVRAM_SLOT == p_dbp_check_request_result.nvram_slot))
        {
            break;
        }

        sstatus |= PVRNVCTLG_InitializeBookedProgramData((void *)&booked);

        if (!(SYSTEM_STATUS_IS_OK(sstatus) && (NVRAM_ILLEGAL_SLOT_NUMBER != p_dbp_check_request_result.nvram_slot)))
        {
            PVR_LOG_ERROR(("PVRNVCTLG_HandlePropertyUpdate: Failed to get NVRAM slot prog_id[%lu] ",
                *prog_id));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        status = STORAGE_API_GetBookedProgram(&booked, p_dbp_check_request_result.nvram_slot);

        if (OK != status)
        {
            PVR_LOG_ERROR(("PVRNVCTLG_HandlePropertyUpdate: Failed to get NVRAM slot[%lu] prog_id[%lu] ",
                p_dbp_check_request_result.nvram_slot, *prog_id));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        for (indx = 0; indx < update_content_element->num_of_properties; indx++)
        {
            PVR_LOG_INFO1(("update_content_element->num_of_properties [%ld] pvr_property_id[%ld]",
                update_content_element->num_of_properties, update_content_element->content_property[indx].pvr_property_id));

            switch (DP_DB_GetSQLDataType(db_type,
                update_content_element->content_property[indx].pvr_property_id))
            {
                case SQL_DATATYPE_INTEGER:
                    is_updated |= SetPropNumber(&booked,
                        update_content_element->content_property[indx].property_value.integer_value,
                        update_content_element->content_property[indx].pvr_property_id);
                    break;

                default:
                    break;
            }
        }

        if (is_updated)
        {
            status = STORAGE_API_PutBookedProgram(&booked, p_dbp_check_request_result.nvram_slot);
            sstatus = (status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK;
        }

    }while(FALSE);

    PVR_LOG_INFO1(("PVRNVCTLG_HandlePropertyUpdate : status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS PVRNVCTLG_StartChangeProcess(_in_ ULONG prog_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRNVCTLG_FinishChangeProcess(_in_ ULONG prog_id, _in_ BOOLEAN commit)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    SYSTEM_STATUS status                   = SYSTEM_STATUS_NOT_OK;
    NVRAM_BOOKED_PROGRAM booked_program    = {0};
    ULONG                   nvram_slot_num = NVRAM_ILLEGAL_SLOT_NUMBER;
    EMD_PLANNER_PROP pvr_prop_id           = EMD_PLANNER_PROP_NVRAM_SLOT_NUM;
    USHORT no_of_properties                = 1;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_FinishChangeProcess");
    PVR_LOG_FN_ENTRY();
    sstatus = PVRQUERY_Util_GetNumberPropertiesFromProgID(prog_id, &pvr_prop_id,
            &nvram_slot_num,
            &no_of_properties,
            UPDATE_FROM_NVRAM);
    if (SYSTEM_STATUS_IS_OK(sstatus))
    {
        status = STORAGE_API_GetBookedProgram(&booked_program, (USHORT)nvram_slot_num);

        sstatus = ((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    }
    if (commit == TRUE)
    {
        booked_program.commited = commit;
    }
    else
    {
        sstatus = PVRNVCTLG_InitializeBookedProgramData(&booked_program);
    }

    if (SYSTEM_STATUS_IS_OK(sstatus))
    {
        status = STORAGE_API_PutBookedProgram((void *)&booked_program, nvram_slot_num);
        sstatus = ((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    }

    /* Now update in the reminder db in case of zapper boxes*/
    PVR_LOG_INFO1(("PVRNVCTLG_FinishChangeProcess : status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}


SYSTEM_STATUS PVRNVCTLG_GetContent(_in_ ULONG program_id,_in_out_ DBP_CONTENT_RESULT_PROPERTY *property)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_GetContent");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVRNVCTLG_GetContent : status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS PVRNVCTLG_InitializeBookedProgramData(_out_ void *param)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    NVRAM_BOOKED_PROGRAM *booked_program = (NVRAM_BOOKED_PROGRAM *)param;

    if(booked_program != NULL)
    {
        booked_program->_inuse_and_checksum                 = (UBYTE)0;
        booked_program->booking_status                      = NVRAM_ILLEGAL_BOOKING_STATUS;
        booked_program->event_ref.event_id                  = NVRAM_ILLEGAL_EVENT_ID;
        booked_program->event_ref.service_id                = NVRAM_ILLEGAL_SERVICE_ID;
        booked_program->event_ref.transport_stream_id       = NVRAM_ILLEGAL_TRANSPORT_STREAM_ID;
        booked_program->event_ref.original_network_id       = NVRAM_ILLEGAL_ORIGINAL_NETWORK_ID;
        memset(booked_program->extra_data,0,EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM);
        booked_program->pseudo_ch                           = NVRAM_ILLEGAL_PSEUDO_CHANNEL;
        memset(booked_program->event_name,0,EPGE_NV_MAX_EVENT_NAME_SIZE);
        booked_program->content                             = NVRAM_ILLEGAL_CONTENT;
        booked_program->rating                              = NVRAM_ILLEGAL_RATING;
        booked_program->booking_flags                       = NVRAM_ILLEGAL_BOOKING_FLAG;
        booked_program->start_date                          = NVRAM_ILLEGAL_START_DATE;
        booked_program->start_time                          = NVRAM_ILLEGAL_START_TIME;
        booked_program->duration                            = NVRAM_ILLEGAL_DURATION;
        booked_program->ppv_slot                            = NVRAM_ILLEGAL_PPV_SLOT;
        booked_program->currency_format_num                 = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
        booked_program->price_value                         = NVRAM_ILLEGAL_PRICE_VALUE;
        booked_program->prog_handle                         = NVRAM_ILLEGAL_PROG_HANDLE;
        booked_program->commited                            = (UBYTE)FALSE;
        status = DP_API_STATUS_OK;
    }

    return (status);
}

/*
 * - Only for reminders
 * API to retreive content information by current system mode ie., zapper/dvrlite
 * Reminder reboot case few information will be maintained in NVRAM remaining need
 * to be fetched from stream ie.,Service Name, Genre...
 * For rec/pdl all data will be fetched from Storage
 */
SYSTEM_STATUS PVRNVCTLG_GetContentByProp(_in_ DBP_CONTENT_REQUEST *content_request,
                                         _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG num_items_request = content_request->num_of_req_results;
    ULONG cnt = 0;
    DBP_CHECK_REQUEST dbp_check_request = {0};
    DBP_CHECK_REQUEST_RESULT *p_dbp_check_request_result = NULL;
    USHORT col_offset = 0;
    BOOLEAN is_reminder_in_ram = FALSE;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_GetContentByProp");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* Break if no results fetched */
        if (0 == content_result->num_of_results_filled)
        {
            PVR_LOG_INFO2(("num_of_results_filled [%u]", content_result->num_of_results_filled));
            break;
        }

        /*
         * - Check any property required to fetch from Stream
         * - Get Event ref by Unique Prog ID to fetch info from stream
         * - Analysis for adding use case
         */
        for (col_offset = 0; col_offset < content_request->content_req_prop.num_props; col_offset++)
        {
            if (IsGetPropertySupported(content_request->content_req_prop.prop_id_list[col_offset]))
            {
                break;
            }
        }

        /* Break if No NVRAM properties for this array of item */
        if (col_offset == content_request->content_req_prop.num_props)
        {
            PVR_LOG_INFO2(("No dynamic property required"));
            break;
        }

        p_dbp_check_request_result = (DBP_CHECK_REQUEST_RESULT *)DP_Malloc(
                                        sizeof (DBP_CHECK_REQUEST_RESULT) * num_items_request);
        if (NULL == p_dbp_check_request_result)
        {
            status = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_WARN(("DP_Malloc failed for No result acquired"));
        }
        else
        {
            dbp_check_request.type = DBP_CHECK_REQUEST_TYPE_CONTENT_REQUEST;
            dbp_check_request.data.content_request = content_request;
            PVRQUERY_CheckRequestEventType(&dbp_check_request,
                                            p_dbp_check_request_result,
                                            &num_items_request);

            for (cnt = 0; cnt < num_items_request; cnt++)
            {
                if (TRUE == p_dbp_check_request_result[cnt].is_reminder_in_ram)
                {
                    is_reminder_in_ram = TRUE;
                }
            }

            /*
                For zapper or lite boxes, there are chances of having
                reminders persisted only in nvram, which means on reboot
                db is populated from nvram and will not have all
                SI data necessary as if in PVR boxes. Hence for reminders
                alone, get properties should be queried also from
                stream not only from db.
            */
            if (TRUE == is_reminder_in_ram)
            {
                status = GetContentByProp(p_dbp_check_request_result,
                                          num_items_request,
                                          content_request, content_result);
            }
        }
    }while (FALSE);

    if (NULL != p_dbp_check_request_result)
    {
        DP_Free(p_dbp_check_request_result);
    }

    PVR_LOG_INFO1(("status[0x%x]", status));
    PVR_LOG_FN_EXIT (status);
    return status;
}

static SYSTEM_STATUS GetContentByProp(_in_ DBP_CHECK_REQUEST_RESULT *p_dbp_check_request_result,
                                      _in_ ULONG num_items,
                                      _in_ DBP_CONTENT_REQUEST *content_request,
                                      _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    STATUS status = ERROR;
    USHORT col_offset = 0;
    USHORT row_offset = 0;
    USHORT indx = 0;
    NVRAM_BOOKED_PROGRAM booked = {0};

    PVRDB_SQL_DATATYPE          data_type = SQL_DATATYPE_NONE;
    XDATA   xdata_temp;
    ULONG   nvram_slot = 0;

    PVR_DECLARE_FUNCTION("GetContentByProp");
    PVR_LOG_FN_ENTRY();

    for (row_offset = 0; row_offset < num_items; row_offset++)
    {
        indx = row_offset * content_request->content_req_prop.num_props;

        if (p_dbp_check_request_result[row_offset].nvram_slot != DBP_ILLEGAL_NVRAM_SLOT)
        {
            status = STORAGE_API_GetBookedProgram(&booked, p_dbp_check_request_result[row_offset].nvram_slot);
            sstatus = ((status == OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);

            PVR_LOG_INFO1((" sstatus[%u] ONI[%d] TSI[%d] SID[%d] EID[%d] slot_no[%d]",
                sstatus,
                booked.event_ref.original_network_id,
                booked.event_ref.transport_stream_id,
                booked.event_ref.service_id,
                booked.event_ref.event_id,
                p_dbp_check_request_result[row_offset].nvram_slot));

            if (!SYSTEM_STATUS_IS_OK(sstatus))
                break;

            for (col_offset = 0; col_offset < content_request->content_req_prop.num_props; col_offset++)
            {
                if (IsGetPropertySupported(content_request->content_req_prop.prop_id_list[col_offset]))
                {
                    data_type = DP_DB_GetSQLDataType(PVRDB_DB_TYPE_PLANNER,
                                    content_request->content_req_prop.prop_id_list[col_offset]);
                    if (SQL_DATATYPE_VARCHAR == data_type)
                    {
                        sstatus = PVRNVCTLG_GetPropString(
                                            &booked,
                                            content_request->content_req_prop.prop_id_list[col_offset],
                                            &(content_result->content_res_props[indx + col_offset].char_value.length),
                                            content_result->content_res_props[indx + col_offset].char_value.char_value);
                    }
                    else if ((SQL_DATATYPE_INTEGER == data_type) || (SQL_DATATYPE_INT == data_type))
                    {
                        sstatus = PVRNVCTLG_GetPropNumber(
                                            nvram_slot,
                                            &booked,
                                            content_request->content_req_prop.prop_id_list[col_offset],
                                            content_result->content_res_props[indx + col_offset].integer_value);
                    }
                    else if (TRUE == IsDataTypePropData(content_request->content_req_prop.prop_id_list[col_offset]))
                    {
                        xdata_temp.data = (XUCHAR *)content_result->content_res_props[indx + col_offset].priv_value.priv_value;
                        xdata_temp.length = (XUSHORT)content_result->content_res_props[indx + col_offset].priv_value.size;
                        sstatus = PVRNVCTLG_GetPropData(
                                            nvram_slot,
                                            &booked,
                                            content_request->content_req_prop.prop_id_list[col_offset],
                                            &xdata_temp);
                        content_result->content_res_props[indx + col_offset].priv_value.size = (ULONG)xdata_temp.length;
                    }
                }
            }
        }
    }

    PVR_LOG_INFO1(("status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

/*
 * For Non-PVR case only NVRAM_BOOKED_PROGRAM will be stored, other informations
 * need to be fetched from stream and EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED = TRUE
 * once all stream properties updated and will refered only from db after that.
 * Note: Mandatate
 */
SYSTEM_STATUS PVRNVCTLG_GetContentResult(_in_ ULONG prog_id,
                                         _in_out_ DBP_CONTENT_ELEMENT * result)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    ULONG   cnt = 0;
    ULONG   num_cnt = 0;
    ULONG   num_items = 1;
    DBP_CHECK_REQUEST   dbp_check_request;
    DBP_CHECK_REQUEST_RESULT    dbp_check_request_result = {DBP_INVALID_PROGRAM_ID, 0, 0};
    PVRDB_SQL_DATATYPE      data_type = SQL_DATATYPE_NONE;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT      content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY    content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  *p_content_res_props = NULL;
    EMD_PLANNER_PROP            *p_prop_id_list = NULL;

    do
    {
        for (cnt = 0, num_cnt = 0; cnt < result->num_of_properties; cnt++)
        {
            if (TRUE == IsGetPropertySupported(result->content_property[cnt].pvr_property_id))
            {
                break;
            }
        }

        /* No SI properties need to be acquired */
        if (cnt == result->num_of_properties)
        {
            break;
        }

        dbp_check_request.type = DBP_CHECK_REQUEST_TYPE_PROG_ID;
        dbp_check_request.data.prog_id = prog_id;
        PVRQUERY_CheckRequestEventType(&dbp_check_request,
                                        &dbp_check_request_result,
                                        &num_items);

        if ((num_items == 0)
            || (FALSE == dbp_check_request_result.is_reminder_in_ram))
        {
            break;
        }

        content_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        content_property.property_value.integer_value = prog_id;
        content_request.filter_content.num_of_properties = 1;
        content_request.filter_content.content_property = &content_property;

        /* Allocate for all asked properties, but query will go for less only */
        p_content_res_props = (DBP_CONTENT_RES_PROP_VALUE *)DP_Malloc(
                                sizeof (DBP_CONTENT_RES_PROP_VALUE) * result->num_of_properties);
        if (NULL != p_content_res_props)
        {
            memset(p_content_res_props, 0x00,
                    (sizeof (DBP_CONTENT_RES_PROP_VALUE) * result->num_of_properties));
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        p_prop_id_list = (EMD_PLANNER_PROP *)DP_Malloc(
                                sizeof (EMD_PLANNER_PROP) * result->num_of_properties);
        if (NULL != p_prop_id_list)
        {
            memset(p_prop_id_list, 0x00, (sizeof (EMD_PLANNER_PROP) * result->num_of_properties));
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        for (cnt = 0, num_cnt = 0; cnt < result->num_of_properties; cnt++)
        {
            if (FALSE == IsGetPropertySupported(result->content_property[cnt].pvr_property_id))
            {
                continue;
            }

            p_prop_id_list[num_cnt] = result->content_property[cnt].pvr_property_id;
            data_type = DP_DB_GetSQLDataType(PVRDB_DB_TYPE_PLANNER,
                            result->content_property[cnt].pvr_property_id);
            switch (data_type)
            {
                case SQL_DATATYPE_INTEGER:
                case SQL_DATATYPE_INT:
                    p_content_res_props[num_cnt].integer_value =
                        &(result->content_property[cnt].property_value.integer_value);
                    num_cnt++;
                    break;

                case SQL_DATATYPE_INT64:
                    p_content_res_props[num_cnt].dbp_xi64 =
                        &(result->content_property[cnt].property_value.dbp_xi64);
                    num_cnt++;
                    break;

                case SQL_DATATYPE_CHAR:
                case SQL_DATATYPE_VARCHAR:
                    p_content_res_props[num_cnt].char_value.char_value =
                        result->content_property[cnt].property_value.char_value.char_value;
                    p_content_res_props[num_cnt].char_value.length =
                        result->content_property[cnt].property_value.char_value.length;
                    num_cnt++;
                    break;

                case SQL_DATATYPE_BLOB:
                    p_content_res_props[num_cnt].priv_value.priv_value =
                        result->content_property[cnt].property_value.priv_value.priv_value;
                    p_content_res_props[num_cnt].priv_value.size =
                        result->content_property[cnt].property_value.priv_value.size;
                    num_cnt++;
                    break;
                default:
                    break;
            }
        }

        if (num_cnt > 0)
        {
            content_request.content_req_prop.num_props = num_cnt;
            content_request.content_req_prop.prop_id_list = (ULONG *)p_prop_id_list;
            content_request.num_of_req_results = 1;

            content_result.content_res_props = p_content_res_props;

            GetContentByProp(&dbp_check_request_result,
                                num_items,
                                &content_request, &content_result);
        }
    } while (FALSE);

    if (NULL != p_content_res_props)
    {
        DP_Free(p_content_res_props);
    }

    if (NULL != p_prop_id_list)
    {
        DP_Free(p_prop_id_list);
    }

    return sstatus;
}

SYSTEM_STATUS PVRNVCTLG_Lock(void)
{
    /*No lock being used for NVRAM writes/read from DP*/
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRNVCTLG_Unlock(void)
{
    /*No lock being used for NVRAM writes/read from DP*/
    return DP_API_STATUS_OK;
}

static BOOLEAN IsNVRAMSetProperty(_in_ EMD_PLANNER_PROP prop_id)
{
    BOOLEAN is_updated = TRUE;
    PVR_DECLARE_FUNCTION("IsNVRAMSetProperty");

    switch(prop_id)
    {
        case EMD_PLANNER_PROP_DURATION:
        case EMD_PLANNER_PROP_CHANNEL_NUMBER:
        case EMD_PLANNER_PROP_PARENTAL_RATING:
        case EMD_PLANNER_PROP_CONTENT_FLAG:
        case EMD_PLANNER_PROP_BOOKING_TYPE:
        case EMD_PLANNER_PROP_IS_AUTO_TUNE:
        case EMD_PLANNER_PROP_IS_REMINDER_SHOWN:
        case EMD_PLANNER_PROP_TEMP_BOOKED:
            break;

        default:
            PVR_LOG_INFO1(("Property Not Supported : prop_num = %d", prop_id));
            is_updated = FALSE;
            break;
    }

    return is_updated;
}

/* Notification not handled for updates. Validate the caller before modification */
static BOOLEAN SetPropNumber(_in_ NVRAM_BOOKED_PROGRAM *booked,
                             _in_ ULONG val,
                             _in_ EMD_PLANNER_PROP prop_id)
{
    BOOLEAN is_updated = TRUE;
    PVR_DECLARE_FUNCTION("SetPropNumber");

    switch(prop_id)
    {
        case EMD_PLANNER_PROP_DURATION:
            booked->duration = (USHORT)(val / 1000);
            break;

        case EMD_PLANNER_PROP_CHANNEL_NUMBER:
            booked->pseudo_ch = (USHORT)val;
            break;

        case EMD_PLANNER_PROP_PARENTAL_RATING:
            /*Check for the parental rating event*/
            booked->rating = (USHORT)val;
            break;

        case EMD_PLANNER_PROP_CONTENT_FLAG:
            booked->content= (USHORT)val;
            break;

        /*
         * E_XCATALOG_PROP_BOOKING_TYPE is always returned as F_XBOOKING_TYPE_EXPLICIT
         * Also booking_flags are used to store Remind and Auto Tune Properties
         */
        case EMD_PLANNER_PROP_BOOKING_TYPE:
            if ((val & DBP_BOOKING_TYPE_REMBOOK) == DBP_BOOKING_TYPE_REMBOOK)
            {
                booked->booking_flags = (USHORT)STORAGE_XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND;
            }
            break;

        case EMD_PLANNER_PROP_IS_AUTO_TUNE:
            if (val == TRUE)
            {
                booked->booking_flags = (USHORT)STORAGE_XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND;
            }
            else
            {
                booked->booking_flags = (USHORT)STORAGE_XTV_BOOKING_TYPE_SCHEDULE_REMIND;
            }
            break;

        case EMD_PLANNER_PROP_IS_REMINDER_SHOWN:
            if (val == TRUE)
            {
                booked->booking_status = BOOKED_PROGRAM_REMINDER_ACCEPTED;
            }
            else if (val == FALSE)
            {
                booked->booking_status = BOOKED_PROGRAM_REMINDER_NOT_SENT;
            }
            break;

        case EMD_PLANNER_PROP_TEMP_BOOKED:
            if (val == FALSE)
            {
                booked->commited = TRUE;
            }
            else
            {
                booked->commited = FALSE;
            }
            break;

        default:
            PVR_LOG_INFO1((" SetPropNumber : Property Not Supported : prop_num = %d",prop_id));
            is_updated = FALSE;
            break;
    }

    return is_updated;
}

SYSTEM_STATUS PVRNVCTLG_AddIPEventToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG program_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_AddIPEventToCatalog");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVRNVCTLG_AddIPEventToCatalog : status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS PVRNVCTLG_AddRBEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                            _in_ ULONG num_of_program_ids,
                                            _in_ ULONG *program_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_AddRBEventToCatalog");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVRNVCTLG_AddRBEventToCatalog : status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

#ifdef ENABLE_SYNC_AND_GO
SYSTEM_STATUS PVRNVCTLG_AddTranscodeToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG src_prog_id,
                    _in_out_ ULONG *trans_prog_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_AddTranscodeToCatalog");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVRNVCTLG_AddTranscodeToCatalog : status[0x%x]", sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}
#endif

static BOOLEAN IsGetPropertySupported(_in_ EMD_PLANNER_PROP prop)
{
    BOOLEAN is_supported = FALSE;
    switch (prop)
    {
        /* Integer properties supported - start */
        case EMD_PLANNER_PROP_GENRE: //E_XCATALOG_PROP_GENRE:
        case EMD_PLANNER_PROP_SUBGENRE:
        case EMD_PLANNER_PROP_EXPIRATION_TIME: //E_XCATALOG_PROP_EXPIRATION_TIME:
        case EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE: //E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:
        case EMD_PLANNER_PROP_SERVICE_TYPE: //E_XCATALOG_PROP_SERVICE_TYPE:
        case EMD_PLANNER_PROP_TEMP_BOOKED: //E_XCATALOG_PROP_TEMP:
        case EMD_PLANNER_PROP_IS_CA_VIEWED: //E_XCATALOG_PROP_CA_VIEWED:
        case EMD_PLANNER_PROP_RADIO_SERVICE_TYPE: //E_XCATALOG_PROP_RADIO_SERVICE:
        case EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV: //E_XCATALOG_PROP_IPPV:
            is_supported = TRUE;
            break;
        /* Integer properties supported - end */

        /* String properties supported - start */
        case EMD_PLANNER_PROP_CHANNEL_NAME: //E_XCATALOG_PROP_CHANNEL_NAME
        case EMD_PLANNER_PROP_SYNOPSIS: //E_XCATALOG_PROP_EXT_EVENT_DESCR
        case EMD_PLANNER_PROP_PRICE: //E_XCATALOG_PROP_PRICE_STR:
            is_supported = TRUE;
            break;
        /* String properties supported - end */

        /* Data properties supported - start */
        case EMD_PLANNER_PROP_CA_SERV_DATA: //E_XCATALOG_PROP_CA_SERV_DATA:
        case EMD_PLANNER_PROP_OPPV_OPCODE: //E_XCATALOG_PROP_OPPV_OPCODE:
        case EMD_PLANNER_PROP_EPG_INFO_BITS: //E_XCATALOG_PROP_EPG_PRIVATE_DATA:
            is_supported = TRUE;
            break;
        /* Data properties supported - end */

        default:
            break;
    }

    return is_supported;
}

static BOOLEAN IsDataTypePropData(_in_ EMD_PLANNER_PROP prop)
{
    BOOLEAN is_prop_data = FALSE;

    switch (prop)
    {
        case EMD_PLANNER_PROP_CA_SERV_DATA:
        case EMD_PLANNER_PROP_OPPV_OPCODE:
        case EMD_PLANNER_PROP_EPG_INFO_BITS:
            is_prop_data = TRUE;
            break;

        default:
            break;
    }

    return is_prop_data;
}

SYSTEM_STATUS PVRNVCTLG_GetPropNumber(_in_ ULONG nvram_slot,
                            _in_ NVRAM_BOOKED_PROGRAM *booked,
                            _in_ EMD_PLANNER_PROP prop,
                            _in_out_ ULONG *pVal)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    STATUS      status = OK;
    ULONG       expiration_date = 0;
    UBYTE       event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};
    UBYTE       event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE       ev_content = 0;
    UBYTE       ev_nibbles = 0;
    UBYTE       serv_type = 0;
    LOCATOR     dvb_loc = {0};
    SERVICE_REF serv_ref = {0};
    EXTENDED_EVENT_INFO event_extended_info = {0};
    UBYTE component_type = 0;
    UBYTE stream_content = 0;

    PVR_DECLARE_FUNCTION("PVRNVCTLG_GetPropNumber");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1((" ENTERING prop[%u]", prop));

    if(IsGetPropertySupported(prop))
    {
        status = OK;
        switch(prop)
        {
            case EMD_PLANNER_PROP_GENRE: //E_XCATALOG_PROP_GENRE:
            case EMD_PLANNER_PROP_SUBGENRE:
                /*****************************
                  VOD needs to be considered
                *****************************/
                event_extended_info.event_synopsis = &event_synposis[0];
                event_extended_info.event_title = event_title;
                event_extended_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
                event_extended_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;


                APIPfCommenceEventPFEnquiry();
                status = APIPfEventContent(&(booked->event_ref), &ev_content, &ev_nibbles);

                if(status == OK)
                {
                    event_extended_info.event_genre = ev_content;
                }

                APIPfFinishEventPFEnquiry();

                PVR_LOG_INFO2((" GetPropNumber::APIPfEventContent::ev_content = %d status = %d ev_nibbles = %d ",
                    ev_content, status, ev_nibbles));

                if(status != OK)
                {
                    dvb_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
                    dvb_loc.loc.evt_ref.event_id = booked->event_ref.event_id;
                    dvb_loc.loc.evt_ref.service_id = booked->event_ref.service_id;
                    dvb_loc.loc.evt_ref.transport_stream_id = booked->event_ref.transport_stream_id;
                    dvb_loc.loc.evt_ref.original_network_id = booked->event_ref.original_network_id;
                    status = DVBEIM_GetExtendedEventInfo(&dvb_loc, &event_extended_info);
                }

                /* Sometimes during bootup, status other than XSTATUS_OK is recieved and so is returned, which leaves parental rating missing.
                In order to fix this problem we should pass XSTATUS_OK with pVal = 0*/
                if(status == OK)
                {
                    if (EMD_PLANNER_PROP_GENRE == prop)
                    {
                        *pVal = (event_extended_info.event_genre & 0xF0) >> 4;
                    }
                    else
                    {
                        *pVal = (event_extended_info.event_genre & 0x0F);
                    }
                }
                else
                {
                    status = OK;
                    *pVal = 0;
                }
                PVR_LOG_INFO2((" GetPropNumber::APIPfEventContent:: prop[%u] genre and sub genre[0x%x] pVal[0x%x]",
                    prop, event_extended_info.event_genre, *pVal));
                break;

            case EMD_PLANNER_PROP_EXPIRATION_TIME: //E_XCATALOG_PROP_EXPIRATION_TIME:
                if(nvram_slot >= FIRST_NVRAM_PPV_SLOT)
                {
                    sstatus = f_nvramGetData(booked, DBP_NV_DATA_ID_PPV_EXPIRATION_DATE_TRY_STREAM,
                                (nvram_slot - FIRST_NVRAM_PPV_SLOT),(void*)&expiration_date);
                    if (sstatus == DP_API_STATUS_OK)
                    {
                        status = OK;
                    }
                }
                else
                {
                    /* Always it should return status OK for Non-PPV event*/
                    *pVal = 0;
                    status = OK;
                }
                break;

            case EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE: //E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:
                serv_ref.original_network_id = booked->event_ref.original_network_id;
                serv_ref.transport_stream_id = booked->event_ref.transport_stream_id;
                serv_ref.service_id = booked->event_ref.service_id;
                sstatus = f_getServTypeFromServRef(&serv_ref, &serv_type);
                if (sstatus == DP_API_STATUS_OK)
                {
                    status = XSTATUS_OK;
                    if (serv_type == SRVC_TYPE_AVC_HD_DIGITAL_TV)
                    {
                        *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                    }
                    else if (serv_type ==  SRVC_TYPE_3D_HD_DIGITAL_TV)
                    {
                        *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
                    }
                    else if (serv_type ==  SRVC_TYPE_HEVC_DIGITAL_TV)
                    {
                        if(DP_API_STATUS_OK == f_compTypeFromServRef(&serv_ref, &component_type))
                        {
                            *pVal = (component_type == COMPONENT_TYPE_HEVC_UHD_VIDEO ) ? XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K : XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                        }
                        else
                        {
                        /*for 4k sevice if LPSSERVICE_GetStreamCompType is returning an error by defualt we are filling resolution type as HD*/
                            *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                            PVR_LOG_INFO1((" LPSSERVICE_GetStreamCompType default value = %d", *pVal));
                        }
                    }
                    else if (serv_type ==  SRVC_TYPE_HEVC_HDR_DIGITAL_TV)
                    {
                        if((DP_API_STATUS_OK == f_StreamContentTypeFromServRef(&serv_ref, &stream_content)) &&\
                           (DP_API_STATUS_OK == f_compTypeFromServRef(&serv_ref, &component_type)))
                        {
                            if(STREAM_CONTENT_TYPE_HDR10 == stream_content)
                            {
                                if((component_type == COMPONENT_TYPE_HEVC_UHD_HDR_PQ_120_FPS_VIDEO) ||\
                                   (component_type == COMPONENT_TYPE_HEVC_UHD_HDR_PQ_60_FPS_VIDEO))
                                {
                                    *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10;
                                }
                                else
                                {
                                    *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                                }
                            }
                            else if(STREAM_CONTENT_TYPE_HLG == stream_content)
                            {
                                if((component_type == COMPONENT_TYPE_HEVC_UHD_HDR_HLG_100_FPS_VIDEO) ||\
                                   (component_type == COMPONENT_TYPE_HEVC_UHD_HDR_HLG_120_FPS_VIDEO))
                                {
                                    *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG;
                                }
                                else
                                {
                                    *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                                }
                            }
                        }
                        else
                        {
                            /*for HDR sevice if LPSSERVICE_GetStreamCompType is returning an error by defualt we are filling resolution type as HD*/
                            *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                            PVR_LOG_INFO1((" LPSSERVICE_GetStreamCompType default value = %d", *pVal));
                        }
                    }
                    else
                    {
                        *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
                    }
                }
                break;

            case EMD_PLANNER_PROP_SERVICE_TYPE: //E_XCATALOG_PROP_SERVICE_TYPE:
                serv_ref.original_network_id = booked->event_ref.original_network_id;
                serv_ref.transport_stream_id = booked->event_ref.transport_stream_id;
                serv_ref.service_id = booked->event_ref.service_id;
                sstatus = f_getServTypeFromServRef(&serv_ref, &serv_type);
                if (sstatus == DP_API_STATUS_OK)
                {
                    status = XSTATUS_OK;
                    *pVal = (ULONG)serv_type;
                }
                break;

/*********************************** boolean props from PSCLITE_GetPropBool ****************************************/
            case EMD_PLANNER_PROP_TEMP_BOOKED: //E_XCATALOG_PROP_TEMP:
                *pVal = (booked->commited > 0) ? FALSE : TRUE;
                break;

            case EMD_PLANNER_PROP_IS_CA_VIEWED: //E_XCATALOG_PROP_CA_VIEWED:
                if(nvram_slot >= FIRST_NVRAM_PPV_SLOT)
                {
                    sstatus = f_nvramGetData(booked, DBP_NV_DATA_ID_PPV_VIEWED_FLAG_TRY_STREAM,
                                (nvram_slot - FIRST_NVRAM_PPV_SLOT), (void*)pVal);
                    if (sstatus == DP_API_STATUS_OK)
                    {
                        status = OK;
                    }
                }
                break;

            case EMD_PLANNER_PROP_RADIO_SERVICE_TYPE: //E_XCATALOG_PROP_RADIO_SERVICE:
                serv_ref.original_network_id = booked->event_ref.original_network_id;
                serv_ref.transport_stream_id = booked->event_ref.transport_stream_id;
                serv_ref.service_id = booked->event_ref.service_id;
                sstatus = f_getServTypeFromServRef(&serv_ref, &serv_type);
                if (sstatus == DP_API_STATUS_OK)
                {
                    status = XSTATUS_OK;
                    if (serv_type == SRVC_TYPE_DIGITAL_RADIO ||
                        serv_type == SRVC_TYPE_FM_RADIO)
                    {
                        *pVal = XTRUE;
                    }
                    else
                    {
                        *pVal = XFALSE;
                    }
                }
                break;

            case EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV:
                *pVal = IsValidPurchaseSlot(booked->ppv_slot);
                break;

            default:
                PVR_LOG_INFO2((" Property Not Supported : prop = %d", prop));
                /*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
                status = XSTATUS_OK;
                break;
        }
    }
    else
    {
        /*Property is dummy so just return OK*/
        status = OK;
    }

    PVR_LOG_INFO1(("EXITING GetPropNumber prop[%u] *pval[%d]", prop, *pVal));

    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS PVRNVCTLG_GetPropString(_in_ NVRAM_BOOKED_PROGRAM *booked,
                                    _in_ EMD_PLANNER_PROP prop,
                                    _in_out_ ULONG *dest_len,
                                    _in_out_ UBYTE *str)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    XSTATUS status = XSTATUS_ERROR;
    USHORT  length  = MAX_DVB_TITLE;
    UBYTE   service_title[MAX_DVB_TITLE + 1]= {0};
    UBYTE   *p_synopsis = NULL;
    EXTENDED_EVENT_INFO event_extended_info = {0};
    LOCATOR dvb_loc = {0};

    PVR_DECLARE_FUNCTION("PVRNVCTLG_GetPropString");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1((" ENTERING prop[%u]", prop));

    if((str != NULL) && (IsGetPropertySupported(prop)))
    {
        switch(prop)
        {
            case EMD_PLANNER_PROP_CHANNEL_NAME: //E_XCATALOG_PROP_CHANNEL_NAME
            {
                dvb_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                dvb_loc.loc.srv_ref.service_id = booked->event_ref.service_id;
                dvb_loc.loc.srv_ref.original_network_id = booked->event_ref.original_network_id;
                dvb_loc.loc.srv_ref.transport_stream_id = booked->event_ref.transport_stream_id;

                length = MAX_DVB_TITLE;
                status = DBUTIL_GetServiceName(&dvb_loc, service_title, &length);
                if (status == OK)
                {
                    if (*dest_len < length)
                    {
                        length = *dest_len;
                    }
                    else
                    {
                        *dest_len = length;
                    }

                    APIStrnCpy(str, service_title, length);
                }

                PVR_LOG_INFO1(("status[%u]", status));
            }
            break;

        case EMD_PLANNER_PROP_SYNOPSIS: //E_XCATALOG_PROP_EXT_EVENT_DESCR
            /*******************************
                Need to consider VOD case
            ********************************/
            dvb_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
            dvb_loc.loc.evt_ref.event_id = booked->event_ref.event_id;
            dvb_loc.loc.evt_ref.service_id = booked->event_ref.service_id;
            dvb_loc.loc.evt_ref.original_network_id = booked->event_ref.original_network_id;
            dvb_loc.loc.evt_ref.transport_stream_id = booked->event_ref.transport_stream_id;

            status = DVBEIM_GetExtendedEventInfo(&dvb_loc, &event_extended_info);

            if (status == OK)
            {
                p_synopsis = event_extended_info.event_synopsis;
                length = event_extended_info.event_synopsis_length;
            }
            else
            {
                /* Not a time based search */
#ifdef FEATURE_EXT_EVENT_INFO
                status = ENGAPIDvbEimGetExtendedEventDescription(&dvb_loc, p_synopsis, &length, 0);
#endif
            }

            if (status == OK)
            {
                if (*dest_len < length)
                {
                    length = *dest_len;
                }
                else
                {
                    *dest_len = length;
                }

                APIStrnCpy(str, p_synopsis, length);
                PVR_LOG_INFO1((" status[%u] string[%s]", status, p_synopsis));
            }
            break;

            case EMD_PLANNER_PROP_PRICE:
                f_getPriceString(booked->price_value, booked->currency_format_num, str);
                status = XSTATUS_OK;
                break;

            default:
                PVR_LOG_INFO1((" Property Not Supported : prop = %d", prop));
                /*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
                status = XSTATUS_OK;
                break;
        }
    }
    else
    {
        /*Property is dummy so just return OK*/
        status = XSTATUS_OK;
    }


    PVR_LOG_INFO1((" EXITING GetPropString status= %d",status));

    sstatus = XSTATUS_TO_SYSTEM_STATUS(status);
    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS PVRNVCTLG_GetPropData(_in_ ULONG nvram_slot,
                                    _in_ NVRAM_BOOKED_PROGRAM *booked,
                                    _in_ EMD_PLANNER_PROP prop,
                                    _out_ void *pData)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    XSTATUS status = XSTATUS_ERROR;
    STATUS ret_status = ERROR;
    SERVICE_REF service_ref =   {0};
    CONTENT_IDENTIFIER  content_id = {{0}};
    XDATA *data = pData;

    PVR_DECLARE_FUNCTION("GetPropData");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1((" ENTERING GetPropData prop[%u]", prop));

    if(IsGetPropertySupported(prop))
    {
        switch(prop)
        {
            case EMD_PLANNER_PROP_CA_SERV_DATA: //E_XCATALOG_PROP_CA_SERV_DATA:
                if(nvram_slot >= FIRST_NVRAM_PPV_SLOT)
                {
                    sstatus = f_nvramGetData(booked, DBP_NV_DATA_ID_CA_SERV_DATA,
                                    (nvram_slot - FIRST_NVRAM_PPV_SLOT),(void*)pData);
                    if (sstatus == DP_API_STATUS_OK)
                    {
                        status = OK;
                    }
                }
                break;

            case EMD_PLANNER_PROP_OPPV_OPCODE: //E_XCATALOG_PROP_OPPV_OPCODE:
                service_ref.original_network_id = booked->event_ref.original_network_id;
                service_ref.service_id          = booked->event_ref.service_id;
                service_ref.transport_stream_id = booked->event_ref.transport_stream_id;

                ret_status = APISchGetContentIdentifier(booked->event_ref.event_id,
                                service_ref, OPPV_CONTENT_IDENTIFIER, &content_id);
                if (ret_status == OK)
                {
                    memcpy(data->data,content_id.oppv_content_identifier,data->length);
                    status = XSTATUS_OK;
                }
                break;

            case EMD_PLANNER_PROP_EPG_INFO_BITS: //E_XCATALOG_PROP_EPG_PRIVATE_DATA:
                service_ref.service_id          = booked->event_ref.service_id;
                service_ref.original_network_id = booked->event_ref.original_network_id;
                service_ref.transport_stream_id = booked->event_ref.transport_stream_id;
                ret_status = APIGetSchEpgInformation(service_ref,
                                booked->event_ref.event_id,
                                (UBYTE *)data->data,
                                (UBYTE)data->length);
                status = ((ret_status == OK) ? XSTATUS_OK : XSTATUS_ERROR);
                break;

            default:
                PVR_LOG_INFO1((" GetPropData : Property Not Supported : prop = %d", prop));
                /*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
                status = XSTATUS_OK;
                break;
        }
    }
    else
    {
        /*Property is dummy so just return OK*/
        status = XSTATUS_OK;
    }

    PVR_LOG_INFO1((" EXITING GetPropData status = %d ",status));

    sstatus = XSTATUS_TO_SYSTEM_STATUS(status);
    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

BOOLEAN PVRNVCTLG_IsEventAvailable(_in_ ULONG prog_id)
{
    ULONG                   nvram_slot_num      = NVRAM_ILLEGAL_SLOT_NUMBER;
    EMD_PLANNER_PROP        pvr_prop_id         = EMD_PLANNER_PROP_NVRAM_SLOT_NUM;
    USHORT                  no_of_properties    = 1;
    BOOLEAN                 is_avail            = FALSE;

    if ((DP_API_STATUS_OK == PVRQUERY_Util_GetNumberPropertiesFromProgID(prog_id,
                                                      &pvr_prop_id,
                                                      &nvram_slot_num,
                                                      &no_of_properties,
                                                      UPDATE_FROM_NVRAM)) &&
        (NVRAM_ILLEGAL_SLOT_NUMBER != nvram_slot_num))
    {
        is_avail = TRUE;
    }

    return is_avail;
}

static BOOLEAN IsValidPurchaseSlot(_in_ UBYTE ppv_slot)
{
    BOOLEAN is_valid = FALSE;

    if ((DBP_ILLEGAL_PPV_SLOT != ppv_slot) && (DBP_PURCHASE_SLOT_INVALID != ppv_slot))
    {
        is_valid = TRUE;
    }
    return is_valid;
}

static XSTATUS DeleteItem(_in_ ULONG prog_id, USHORT nvram_slot)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    NVRAM_BOOKED_PROGRAM book_program = {0};
    STATUS status = ERROR;
    UBYTE ppv_viewed_flag = 0;
    BOOLEAN reset_in_nvram = TRUE;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    PVR_DECLARE_FUNCTION("DeleteItem");

    /* Remove item from History only if the event is not viewed */
    if ((nvram_slot >= FIRST_NVRAM_PPV_SLOT) &&
        (nvram_slot < EPGE_NV_NUM_ALLOWED_BOOKINGS))
    {
        if (f_nvramGetData != NULL)
        {
            sstatus = f_nvramGetData(&book_program, DBP_NV_DATA_ID_PPV_VIEWED_FLAG,
                                    (nvram_slot - FIRST_NVRAM_PPV_SLOT), (void*)&ppv_viewed_flag );
            if (ppv_viewed_flag != 0)
            {
				/* PPV Event - Remove from db but Keep in NVRAM from History */
                reset_in_nvram = FALSE;
            }
        }
    }

    if ((reset_in_nvram == TRUE) && (SYSTEM_STATUS_IS_OK(sstatus)))
    {
        sstatus = PVRNVCTLG_InitializeBookedProgramData((void *)&book_program);

        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            /* NON PPV - Remove from catalog as well as NVRAM */
            status = STORAGE_API_PutBookedProgram(&book_program, nvram_slot);
            sstatus = XSTATUS_TO_SYSTEM_STATUS(status);

            filter_content_element.content_property = &filter_prop[0];
            DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_PLANNER_PROP_PROGRAMID,
                                        prog_id,
                                        filter_content_element.num_of_properties);

            DBP_UPDATE_INT_CONTENT_PROP(update_prop,
                                        EMD_PLANNER_PROP_NVRAM_SLOT_NUM,
                                        NVRAM_ILLEGAL_SLOT_NUMBER,
                                        update_content_element.num_of_properties);
            update_content_element.content_property = &update_prop[0];
            PVR_LOG_INFO1(("Updating DB with Illegal NVRAM slot"));
            sstatus = PVRQUERY_UpdateContent(&filter_content_element, &update_content_element, 1);
        }
    }

    PVR_LOG_INFO1((" deleted status[%x] nvram_slot[%d]",sstatus,nvram_slot));
    return sstatus;
}

SYSTEM_STATUS PVRNVCTLG_HandleStrategyChange(_in_ ULONG prog_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    ULONG nvram_slot_num = NVRAM_ILLEGAL_SLOT_NUMBER;
    ULONG is_reminder = FALSE;
    ULONG is_record = FALSE;
    DVB_EVENT_REF dvb_ref = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE] = {0};
    ULONG booking_flags = 0;
    ULONG duration = 0;
    ULONG start_time = 0;
    ULONG channel_number = 0;
    ULONG content_flag = 0;
    ULONG rating = 0;
    ULONG purchase_tag = 0;
    UBYTE offset = 0;
    UBYTE index = 0;
    BOOLEAN event_avialable_in_nvram = FALSE;

    DBP_CONTENT_RES_PROP_VALUE event_response_prop_val[GET_SCHEDULER_EVENT_INFO_PROP_NUM] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_REQUEST request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY event_info_properties[] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG event_info_property_id_list[GET_SCHEDULER_EVENT_INFO_PROP_NUM] = {
                                               EMD_PLANNER_PROP_EVENT_REF,
                                               EMD_PLANNER_PROP_NVRAM_SLOT_NUM,
                                               EMD_PLANNER_PROP_STRATEGY_REMIND,
                                               EMD_PLANNER_PROP_STRATEGY_RECORD,
                                               EMD_PLANNER_PROP_BOOKING_TYPE,
                                               EMD_PLANNER_PROP_DURATION,
                                               EMD_PLANNER_PROP_EVENT_START_TIME,
                                               EMD_PLANNER_PROP_TITLE,
                                               EMD_PLANNER_PROP_CHANNEL_NUMBER,
                                               EMD_PLANNER_PROP_CONTENT_FLAG,
                                               EMD_PLANNER_PROP_PARENTAL_RATING,
                                               EMD_PLANNER_PROP_PURCHASE_TAG
                                         };

    DBP_CONTENT_ELEMENT update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY update_event_info_properties[GET_SCHEDULER_EVENT_INFO_PROP_NUM] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    DP_DELETE_CONTENT_REQ_PARAM del_req_param = INITIALIZE_DP_DELETE_CONTENT_REQ_PARAM;
    DBP_CONTENT_ELEMENT dbp_filter_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY dbp_filter_prop[NUM_OF_UPDATE_PROPERTIES] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    /* Request properties */
    request.content_req_prop.num_props = sizeof(event_info_property_id_list)/sizeof(ULONG);
    request.content_req_prop.prop_id_list = &event_info_property_id_list[0];
    request.filter_content.content_property = &event_info_properties[0];
    request.num_of_req_results = 1;

    DBP_UPDATE_INT_CONTENT_PROP(request.filter_content.content_property,
                                EMD_PLANNER_PROP_PROGRAMID,
                                prog_id,
                                request.filter_content.num_of_properties);

    /* Responce properties */
    result.content_res_props = &event_response_prop_val[0];

    DBP_UPDATE_PRIV_CONTENT_RES_PROP(event_response_prop_val, &dvb_ref, sizeof(DVB_EVENT_REF), offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &nvram_slot_num, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &is_reminder, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &is_record, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &booking_flags, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &duration, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &start_time, offset);
    DBP_UPDATE_CHAR_CONTENT_RES_PROP(event_response_prop_val, event_title, EPGE_NV_MAX_EVENT_NAME_SIZE, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &channel_number, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &content_flag, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &rating, offset);
    DBP_UPDATE_INT_CONTENT_RES_PROP(event_response_prop_val, &purchase_tag, offset);

    sstatus = PVRQUERY_GetContent(&request, &result);

    if (DP_API_STATUS_OK == sstatus)
    {

        update_content_element.content_property =  &update_event_info_properties[0];

        update_event_info_properties[0].property_value.priv_value.size= sizeof(DVB_EVENT_REF);


        for (index = 0; index < GET_SCHEDULER_EVENT_INFO_PROP_NUM; ++index)
        {
            update_event_info_properties[index].pvr_property_id = event_info_property_id_list[index];
        }

        update_content_element.num_of_properties = GET_SCHEDULER_EVENT_INFO_PROP_NUM;

        update_event_info_properties[0].property_value.priv_value.priv_value= &dvb_ref;
        update_event_info_properties[1].property_value.integer_value = nvram_slot_num;
        update_event_info_properties[2].property_value.integer_value = is_reminder;
        update_event_info_properties[3].property_value.integer_value = is_record;
        update_event_info_properties[4].property_value.integer_value = booking_flags;
        update_event_info_properties[5].property_value.integer_value = duration;
        update_event_info_properties[6].property_value.integer_value = start_time;
        update_event_info_properties[7].property_value.char_value.char_value = event_title;
        update_event_info_properties[8].property_value.integer_value = channel_number;
        update_event_info_properties[9].property_value.integer_value = content_flag;
        update_event_info_properties[10].property_value.integer_value = rating;
        update_event_info_properties[11].property_value.integer_value = purchase_tag;
        event_avialable_in_nvram = PVRNVCTLG_IsEventAvailable(prog_id);
        if (TRUE == is_reminder && FALSE == event_avialable_in_nvram)
        {
            PVR_LOG_INFO1(("Strategy Change from recoder to reminder. Adding to NVRam Catalog. Slot Number: %d", nvram_slot_num));
            sstatus = PVRNVCTLG_AddEventToCatalog(&update_content_element, 1, &prog_id, CATALOG_SOURCE_NVRAM);
        }
        else if(TRUE == is_record && TRUE == event_avialable_in_nvram)
        {
            PVR_LOG_INFO1(("Strategy Change from reminder to record. Deleting entry from NVRam catalog. Slot Number: %d", nvram_slot_num));
            dbp_filter_element.content_property = &dbp_filter_prop[0];
            DBP_UPDATE_INT_CONTENT_PROP(dbp_filter_element.content_property,
                                        EMD_PLANNER_PROP_PROGRAMID,
                                        prog_id,
                                        dbp_filter_element.num_of_properties);
            del_req_param.db_type = PVRDB_DB_TYPE_PLANNER;
            del_req_param.dp_content_element = &dbp_filter_element;
            sstatus = PVRNVCTLG_DeleteEventFromCatalog(&del_req_param, CATALOG_SOURCE_NVRAM);
        }
        else
        {
            PVR_LOG_INFO1(("Unhandled case."));
            sstatus = DP_API_STATUS_OK;
        }
    }
    return sstatus;
}


