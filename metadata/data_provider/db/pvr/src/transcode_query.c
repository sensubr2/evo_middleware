/******************************************************************************
 *  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name	: EVO DB
 *       File Name		: transcode_query.c
 *       Author			: Vamsi U,
 *       Created		: 3/11/2015 05:10:00 PM
 *       Originated   	:
 *       Description  	: Transcode Prepared query execution
 *
 ******************************************************************************/
/* Std includes */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* General Includes */
#include "type.h"
/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "sqlite3.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

/* Internal Includes */
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_internal.h"
#include "dp_db_planner.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvr_log.h"
#include "db_util.h"
#include "db_client_api.h"
#include "pvr_access.h"
#include "pvrwrap_ctlg.h"
#include "pvr_util.h"
#include "pvrxctlg.h"
#include "dp_db_util.h"
#include "pvrquery.h"
#include "transcode_prepared_query.h"

extern void PVRCLIENT_NotifyClients(ULONG event, void *payload);

/***************Static functions Declarations*****************************/
static SYSTEM_STATUS AddTranscodeContentToDB(_in_ DBP_CONTENT_ELEMENT    *content_element,
                                    _in_ ULONG                  *p_trans_id,
                                    _in_ ULONG                  num_of_contents,
                                    _in_ BOOLEAN                is_generate_prog_id);

static SYSTEM_STATUS AddTranscodeContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                _in_ ULONG num_of_contents,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _out_ ULONG *out_trans_ids);

/***************Global Functions Definitions*****************************************/

SYSTEM_STATUS DBP_AddTranscodeContent(_in_ DBP_CONTENT_ELEMENT *update_content_element,
                                    _in_ ULONG num_of_programs, _out_ ULONG *trans_prog_id)
{
    DBP_CONTENT_PROPERTY filter_prop[2] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DP_CONTENT_REQUEST req = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_NOTIFY_PL pl    = {0};
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    ULONG *prg_id = NULL;
    ULONG *trans_prof_id = NULL;
    ULONG already_booked_trans_id = 0;

    PVR_DECLARE_FUNCTION("DBP_AddTranscodeContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == update_content_element) || (0 == num_of_programs) || (NULL == trans_prog_id))
        {
            PVR_LOG_FATAL(("DBP_AddTranscodeContent: Invalid params"));
            sys_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (DP_API_STATUS_OK != (sys_status = PVR_WRAP_CTLG_Lock()))
        {
            break;
        }

        /* 1. Inserting content in to Transcode table */
        if (!SYSTEM_STATUS_IS_OK(sys_status = DBP_InsertTranscodeContent(update_content_element, 1, trans_prog_id)))
        {
            PVR_LOG_FATAL(("DBP_InsertTranscodeContent: Failed to add local content to SQL DB"));
            break;
        }

        already_booked_trans_id = *trans_prog_id;

        PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, update_content_element,
                   EMD_TRANSCODE_PROP_PROGRAMID, (void **)&prg_id);

        /* 2. Inserting content in Catalog DB */
        sys_status = PVR_WRAP_CTLG_AddTranscodeItem(update_content_element, *prg_id, &already_booked_trans_id);

        PVR_LOG_INFO1(("src_pro_id[0x%x] trans_id[0x%x] exist_id[0x%x] status[%u]",
            *prg_id, *trans_prog_id, already_booked_trans_id, sys_status));

        req.filter_content.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(req.filter_content.content_property,
            EMD_TRANSCODE_PROP_TRANSCODEID, *trans_prog_id,
            req.filter_content.num_of_properties);

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            /* 3.1. Return value not mandate since add is successful. Update other property in xctlg */
            PVR_WRAP_CTLG_UpdateContent(PVRDB_DB_TYPE_TRANSCODE, &req.filter_content, update_content_element);
        }
        else
        {
            /* 3. If any failure when adding entry into Local catalog then removing from Planner DB as well */
            PVR_LOG_FATAL(("PVR_WRAP_CTLG_AddTranscodeItem: Failed to add local content to Catalog DB[%u]", sys_status));

            PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, update_content_element,
                EMD_TRANSCODE_PROP_TRANSCODE_PROFILE, (void **)&trans_prof_id);

            req.db_type = PVRDB_DB_TYPE_TRANSCODE;
            req.source = CATALOG_SOURCE_PLANNER;

            DBP_DeleteContentEx(&req);
        }

        if (DP_API_STATUS_ALREADY_EXIST == sys_status)
        {
            *trans_prog_id = already_booked_trans_id;
        }
    } while(FALSE);

    PVR_WRAP_CTLG_Unlock();
            /*'transcode booking can be differentiated with progid Transcode prog id starts from 0xc0000000*/
    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        pl.db_type = PVRDB_DB_TYPE_TRANSCODE;
        pl.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
        pl.identifier = *trans_prog_id;
        PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
    }


    PVR_LOG_FN_EXIT (sys_status);
    return sys_status;
}

/* Add the content into PVR - which is provided by the Client */
SYSTEM_STATUS DBP_InsertTranscodeContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                        _in_ ULONG num_of_contents,_out_ ULONG *prog_ids)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    ULONG                   cnt = 0;
    DBP_CONTENT_PROPERTY    *filter_property = NULL;
    DBP_CONTENT_ELEMENT     *filter_content_element = NULL;

    PVR_DECLARE_FUNCTION("DBP_InsertTranscodeContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == content_element) || (0 == num_of_contents))
        {
            PVR_LOG_FATAL(("No properties"));
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        if (NULL == (filter_property = (DBP_CONTENT_PROPERTY *)DP_Malloc(num_of_contents * sizeof(DBP_CONTENT_PROPERTY))))
        {
            PVR_LOG_FATAL(("Memory unavailable to create DBP_CONTENT_PROPERTY"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }
        else
        {
            memset(filter_property, 0, (num_of_contents * sizeof(DBP_CONTENT_PROPERTY)));
        }

        if (NULL == (filter_content_element = (DBP_CONTENT_ELEMENT *)DP_Malloc(num_of_contents * sizeof(DBP_CONTENT_ELEMENT))))
        {
            PVR_LOG_FATAL(("Memory unavailable to create filter_content_element"));
            status = DP_API_STATUS_NO_MEMORY;
            break;
        }
        else
        {
            memset(filter_content_element, 0, (num_of_contents * sizeof(DBP_CONTENT_ELEMENT)));
        }

        for (cnt = 0; cnt < num_of_contents; cnt++)
        {
            filter_content_element[cnt].content_property = &filter_property[cnt];
        }

        status = AddTranscodeContent(content_element, num_of_contents, filter_content_element, prog_ids);

    } while (FALSE);

    if (NULL != filter_property)
    {
        DP_Free(filter_property);
    }

    if (NULL != filter_content_element)
    {
        DP_Free(filter_content_element);
    }

    PVR_LOG_INFO1(("DBP_InsertTranscodeContent: status[%u]", status));
    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS DBP_UpdateTranscodeContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_UpdateTranscodeContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (DP_API_STATUS_OK != (status = PVR_WRAP_CTLG_Lock()))
        {
            break;
        }
        status = DBP_UpdateTranscodeData(filter_content_element, update_content_element, num_of_contents);

        if (DP_API_STATUS_OK == status)
        {
            status = PVRXCTLG_HandleXTVPropertyUpdate(PVRDB_DB_TYPE_TRANSCODE, filter_content_element,update_content_element);
        }
        PVR_WRAP_CTLG_Unlock();

    } while(FALSE);
    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS DBP_UpdateTranscodeData(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    SYSTEM_STATUS           status              = DP_API_STATUS_NOT_OK;
    int                     sql_step_status     = SQLITE_OK;
    ULONG                   *prog_id            = NULL;
    DBP_CONTENT_ELEMENT     filter              = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property    = INITIALIZE_DBP_CONTENT_PROPERTY;

    PVR_DECLARE_FUNCTION("DBP_UpdateTranscodeContent");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (0 == update_content_element->num_of_properties)
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            PVR_LOG_FATAL(("Num. of program is zero"));
            break;
        }

        status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, filter_content_element, EMD_TRANSCODE_PROP_TRANSCODEID, (void **)&prog_id);
        if ((1 == filter_content_element->num_of_properties) && (NULL != prog_id))
        {
            /* if filter is only transcode id, then use the prepared statement to update the properties */
            filter.num_of_properties = 1;
            filter.content_property = &content_property;
            content_property.pvr_property_id = EMD_TRANSCODE_PROP_TRANSCODEID;
            content_property.property_value.integer_value = *prog_id;
            /* Update the content with the list of properties */
            status = TRANSPREPAREDQUERY_UpdateProps(&filter, update_content_element, &sql_step_status);
        }
        else
        {
            /* Check if sql_step_status can be used here */
            status = PVRQUERY_UpdateDVRContentExec(filter_content_element,
                                                   update_content_element,
                                                   PVRDB_DB_TYPE_TRANSCODE);
        }

    } while (FALSE);

    PVRQUERY_VacuumIfRequired(sql_step_status);
    PVR_LOG_FN_EXIT (status);

    return status;
}

SYSTEM_STATUS DBP_DeleteTranscodeContent(_in_ DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str)
{
    DBP_CONTENT_REQUEST req = INITIALIZE_DBP_CONTENT_REQUEST;

    if ((NULL == content_element) || (0 == content_element->num_of_properties))
    {
        PVR_LOG_FATAL(("DBP_DeleteDVRContent:No Programs"));
        return DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    req.db_type = PVRDB_DB_TYPE_TRANSCODE;
    req.filter_str = filter_str;
    memcpy(&req.filter_content, content_element, sizeof(DBP_CONTENT_ELEMENT));

    return DBP_DeleteContentEx(&req);
}

SYSTEM_STATUS DBP_AddTranscodeContentFromXTV( _in_ DBP_CONTENT_ELEMENT *content_element,
                                                    _in_ ULONG num_of_contents)
{
    DBP_NOTIFY_PL pl    = {0};
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    ULONG *trans_prog_id = NULL;

    PVR_DECLARE_FUNCTION("DBP_AddTranscodeContentFromXTV");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((NULL == content_element) || (0 == num_of_contents))
        {
            PVR_LOG_FATAL(("DBP_AddTranscodeContentFromXTV: Invalid params"));
            sys_status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        sys_status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, content_element,
                        EMD_TRANSCODE_PROP_TRANSCODEID, (void **)&trans_prog_id);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PVR_LOG_FATAL(("DBP_AddTranscodeContentFromXTV: prog_id[%lu]", *trans_prog_id));
            break;
        }

        if (DP_API_STATUS_OK != (sys_status = PVR_WRAP_CTLG_Lock()))
        {
            break;
        }

        /* 1. Inserting content in to Transcode table */
        if (!SYSTEM_STATUS_IS_OK(sys_status = AddTranscodeContentToDB(content_element, trans_prog_id, num_of_contents, FALSE)))
        {
            PVR_LOG_FATAL(("DBP_InsertTranscodeContent: Failed to add local content to SQL DB"));
            break;
        }

    } while(FALSE);

    PVR_WRAP_CTLG_Unlock();

    /*'transcode booking can be differentiated with progid Transcode prog id starts from 0xc0000000*/
    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        pl.db_type = PVRDB_DB_TYPE_TRANSCODE;
        pl.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
        pl.identifier = *trans_prog_id;
        PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)&pl);
    }

    PVR_LOG_FN_EXIT (sys_status);
    return sys_status;
}

static SYSTEM_STATUS AddTranscodeContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                _in_ ULONG num_of_contents,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _out_ ULONG *out_trans_ids)
{
    SYSTEM_STATUS    status = DP_API_STATUS_NOT_OK;
    ULONG           *p_trans_id = NULL;
    ULONG           *prog_id_mem = NULL;
    ULONG           count = 0;
    BOOLEAN         is_trns_id_available = FALSE;
    BOOLEAN         is_generate_prog_id = FALSE;
    BOOLEAN         is_insert_new = TRUE;
    ULONG           *trs_prf = NULL;
    ULONG           *prg_id = NULL;

    PVR_DECLARE_FUNCTION("AddTranscodeContent");
    PVR_LOG_INFO1(("AddTranscodeContent"));

    do
    {
        /* This is possible only when XTV tries to add single/list of programs
            or review buffer recording comes from LPS */
        status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, content_element, EMD_TRANSCODE_PROP_TRANSCODEID, (void **)&p_trans_id);

        if (DP_API_STATUS_OK == status)
        {
            PVR_LOG_INFO1(("AddTranscodeContent: prog_id[%lu]", *p_trans_id));
            is_trns_id_available = TRUE;
            is_insert_new = FALSE;
        }

        status = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, content_element,
                    EMD_TRANSCODE_PROP_PROGRAMID, (void **)&prg_id);

        status |= PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANSCODE, content_element,
                    EMD_TRANSCODE_PROP_TRANSCODE_PROFILE, (void **)&trs_prf);

        if (TRUE == is_insert_new)
        {
            if (FALSE == is_trns_id_available)
            {
                if (NULL == (prog_id_mem = (ULONG *)DP_Malloc(num_of_contents * sizeof(ULONG))))
                {
                    PVR_LOG_FATAL(("Memory unavailable to create query"));
                    break;
                }
                else
                {
                    memset(prog_id_mem, 0, (num_of_contents * sizeof(ULONG)));
                }

                p_trans_id = prog_id_mem;
                is_generate_prog_id = TRUE;
            }

            status = AddTranscodeContentToDB(content_element, p_trans_id, num_of_contents,
                        is_generate_prog_id);
        }
        else
        {
            for (count = 0; count < num_of_contents; count++)
            {
                /* assignment is done from caller */
                DBP_UPDATE_INT_CONTENT_PROP(filter_content_element[count].content_property,
                    EMD_TRANSCODE_PROP_TRANSCODEID, p_trans_id[count], filter_content_element[count].num_of_properties);
            }

            /* Update the content with the list of properties
            Need to check when we are handling the temp book flag for now directly calling DBP_UpdateTranscodeContent
            status = TRANSCODEQUERY_UpdateContent(filter_content_element, content_element, num_of_contents);*/

            status = DBP_UpdateTranscodeContent(filter_content_element,
                                                content_element,
                                                num_of_contents);

            PVR_LOG_INFO1(("AddContent: Not added, only updated TRANSCODEQUERY_UpdateContent: status[%u]", status));
        }

        if (NULL != out_trans_ids)
            memcpy(out_trans_ids, p_trans_id, (num_of_contents * sizeof(ULONG)));

    } while (FALSE);

    if (NULL != prog_id_mem)
    {
        DP_Free(prog_id_mem);
    }

    return status;
}

static SYSTEM_STATUS AddTranscodeContentToDB(_in_ DBP_CONTENT_ELEMENT    *content_element,
                                    _in_ ULONG                  *p_trans_id,
                                    _in_ ULONG                  num_of_contents,
                                    _in_ BOOLEAN                is_generate_prog_id)
{
    SYSTEM_STATUS   sstatus         = DP_API_STATUS_OK;
    ULONG           trans_id        = DBP_INVALID_TRANS_ID;
    ULONG           count           = 0;
    BOOLEAN         db_access       = FALSE;
    int             sql_step_status = SQLITE_OK;

    PVR_DECLARE_FUNCTION("AddTranscodeContentToDB");
    PVR_LOG_INFO1(("AddTranscodeContentToDB"));

    do
    {
        if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE))
        {
            PVR_LOG_FATAL(("Write DB Lock failed"));
            sstatus = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        db_access = TRUE;
        for (count = 0; count < num_of_contents; count++)
        {
            if (TRUE == is_generate_prog_id)
            {
                if (XSTATUS_OK != DBP_GetTranscodeTransID((XULONG *)p_trans_id))
                {
                    sstatus = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    trans_id = *p_trans_id;
                }
            }
            else
            {
                trans_id = *p_trans_id;
            }

            if (DBP_INVALID_TRANS_ID != trans_id)
            {
                sstatus = TRANSPREPAREDQUERY_InsertProps(trans_id, content_element, &sql_step_status);
            }
        }
    } while (FALSE);

    if (TRUE == db_access)
    {
        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    }

    PVRQUERY_VacuumIfRequired(sql_step_status);

    PVR_LOG_INFO1(("status[0x%x]", sstatus));
    return sstatus;
}

