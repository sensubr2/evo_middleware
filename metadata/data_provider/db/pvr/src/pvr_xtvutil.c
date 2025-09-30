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
*  Project Name        :  PVR XTV Interface
*  Task/Module Name    :  Utility Module for X37 catalog update
*  File Name           :  pvr_xtvutil.c
*  Author              :
*  Originated          :
*
*  Description         :  Interfaces for Property and Program updates between XTV/Recorder
                          and PVR DB

 - Create the session( 1 session shall have N programs, 1 programs shall have N properties)
 - Update Session will allocate memory for PVR_MAX_XTV_PROG_ID programs and PVR_MAX_XTV_PROPERTY
   properties for each program in ReAllocateContentElement().
   i.e.,(PVR_MAX_XTV_PROG_ID * PVR_MAX_XTV_PROPERTY)
 - DeAllocateContentElement() will free the allocated memory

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
#include "xsignup.h"

/* API includes */
#include "sqlite3.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "apiprov.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "client_cfg.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

#include "dp_api.h"
/* Service includes */
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "db_util.h"

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "signup_util.h"
#include "pvr_util.h"
#include "pvr_prepared_query.h"
#include "dp_db_util.h"

#include "locator.h"
#include "pseudo_tv_core.h"
#include "lpsapi_corestubs.h"

#if 0
#define MOCK_TEST

#define PVR_LOG_INFO1(_x_) printf ("\n func(%s) Line[%d]",__FUNCTION__, __LINE__), printf _x_; printf("\n");
#define PVR_LOG_FATAL(_x_) printf ("\n func(%s) Line[%d]",__FUNCTION__, __LINE__), printf _x_; printf("\n");
#endif

PVR_SESSION_INFO g_pvr_session_info[PVR_MAX_SESSIONS];

#ifdef MOCK_TEST
static void MockTestForSignupGetContent(void);
#endif /*MOCK_TEST*/
#define PVR_XCLIENT_MSG_GROUP                   (F_XCLIENT_MSG_GROUP_CATALOG_RECORD |\
                                                F_XCLIENT_MSG_GROUP_CATALOG_REMINDER | \
                                                F_XCLIENT_MSG_GROUP_XSIGNUP_EVENTS)

#define MAX_NUM_OF_UPDATE_PROPERTIES         (2)


void PVRCLIENT_NotifyClients(ULONG event, void *payload);

static XCLIENT_ID f_pvr_xtv_client_id = XCLIENT_ILLEGAL_ID;

/***************************************/
/* static function decleration-start   */
/***************************************/

static XSTATUS PlannerPopulateContentElement(DBP_DB_TYPE db_type,
                                            DP_CONTENT_ELEMENT *xtv_content_element,
                                            DP_CONTENT_ELEMENT *content_element);
static XSTATUS PlannerReAllocateContentElement(_in_ XUCHAR slot);
static XSTATUS AllotSessionSlot(_in_ DBP_DB_TYPE db_type, _out_ XULONG *session_handle);
static XULONG CreateNewSessionHandle(_in_ XUCHAR slot);
static XUCHAR GetNewSlot(_in_ DBP_DB_TYPE db_type);
static XSTATUS CloseSession(_in_ DBP_DB_TYPE db_type, _in_ XULONG session_handle,_in_ XBOOL commit);
static XSTATUS PlannerAddProgram(_in_ XULONG num_of_ids, _in_ XULONG *id);
static XSTATUS DeAllocateContentElement(_in_ XUCHAR slot);
static XSTATUS PlannerCheckAndAllocateProperty(
                                _in_ DBP_DB_TYPE                db_type,
                                _in_ ULONG                      dbp_prop_id,
                                _in_ DBP_XTV_CONTENT_PROPERTY   *xtv_content_prop,
                                _out_ DBP_CONTENT_PROPERTY      *content_property,
                                _in_  ULONG                     content_property_size,
                                _out_ ULONG                     *update_count);

static XSTATUS AddXClient(_in_ XUCHAR * xtv_client_name,
                            _out_ XCLIENT_ID *pvr_xtv_client_id);

static XSTATUS OpenXClient(_in_ XCLIENT_NOTIFY_TYPE dp_xtv_client_notification_type,
                            _in_ XCLIENT_notifyFUNC dp_xtv_client_notification_function);

static XSTATUS DeleteXClient(_in_ XCLIENT_ID *pvr_xtv_client_id);

static XSTATUS CloseXClient(_in_ XCLIENT_ID pvr_xtv_client_id);

static XSTATUS SetGroupNotificationMask(_in_ XCLIENT_ID dp_xtv_client_id,
                                        _in_ XULONG xtv_notification_mask);

static XSTATUS PSCServerNotificationClBk(_in_ XCLIENT_ID client_id,
                                        _in_ XCLIENT_notifyParams *notification_payload);

#ifdef ENABLE_SYNC_AND_GO
static XSTATUS TranscodeAddProgram(_in_ XULONG num_of_ids, _in_ XULONG *trans_prog_id);
#endif /* ENABLE_SYNC_AND_GO */

/***************************************/
/* static function decleration-end     */
/***************************************/

/***************************************/
/* static function definition-start    */
/***************************************/

static XSTATUS CloseSession(_in_ DBP_DB_TYPE db_type, _in_ XULONG session_handle,_in_ XBOOL commit)
{
    DP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DP_CONTENT_PROPERTY    filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    ULONG prop_id = EMD_PLANNER_PROP_PROGRAMID;
    XSTATUS xstatus = XSTATUS_OK;
    UBYTE slot = DBP_GET_SLOT_INDEX_FROM_SESSION_HANDLE(session_handle);
    XUCHAR count = 0;

    PVR_DECLARE_FUNCTION("CloseSession");

    /* Write into DB */
    for (count = 0; count < g_pvr_session_info[slot].no_of_ids; count++)
    {
        PVR_LOG_INFO1(("CloseSession : prog_id[%lu] slot[%d]",
            g_pvr_session_info[slot].prg_content_element[count].prog_id, slot));

        if (g_pvr_session_info[slot].prg_content_element[count].prog_id != DBP_INVALID_PROGRAM_ID)
        {
            /* Fill Filter properties */
            filter_content_element.content_property = &filter_prop;
            filter_content_element.num_of_properties = 0;

            sstatus = DP_DB_GetPrimaryPropIDFromTableType(db_type,g_pvr_session_info[slot].prg_content_element[count].prog_id,&prop_id);
            if(sstatus == DP_API_STATUS_OK)
            {
                DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
                    prop_id,
                    g_pvr_session_info[slot].prg_content_element[count].prog_id,
                    filter_content_element.num_of_properties);

                if (PVRDB_DB_TYPE_PLANNER == db_type)
                {
                    /* Update the content with the list of properties */
                    sstatus |= PVRQUERY_UpdateContent(&filter_content_element,
                                    &g_pvr_session_info[slot].prg_content_element[count].content_element, 1);
                }
                else if ((PVRDB_DB_TYPE_SIGNUP == db_type)
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                    || (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
                    )
                {
                    /* Update the content with the list of properties */
                    sstatus |= PVRQUERY_SignupUpdateContent(db_type, &filter_content_element,
                                     &g_pvr_session_info[slot].prg_content_element[count].content_element);
                }
#ifdef ENABLE_SYNC_AND_GO
                else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
                {
                    /* Update the content with the list of properties */
                    sstatus |= DBP_UpdateTranscodeData(&filter_content_element,
                                    &g_pvr_session_info[slot].prg_content_element[count].content_element, 1);
                }
#endif
            }
        }
    }

    xstatus = SYSTEM_STATUS_TO_XSTATUS(sstatus);
    return xstatus;
}

static XSTATUS PlannerUpdatePropertyInSession(_in_ XULONG session_handle,
                                    _in_ XULONG program_id,
                                    _in_ DBP_XTV_CONTENT_ELEMENT *content_element)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUCHAR slot     = PVR_MAX_SESSIONS;
    XUCHAR count    = 0;
    DBP_DB_TYPE db_type = PVRDB_DB_TYPE_MAX;

    PVR_DECLARE_FUNCTION("PlannerUpdatePropertyInSession");

    slot = DBP_GET_SLOT_INDEX_FROM_SESSION_HANDLE(session_handle);
    db_type = g_pvr_session_info[slot].db_type;
    if (PVR_MAX_SESSIONS == slot)
    {
        PVR_LOG_FATAL(("PlannerUpdatePropertyInSession: No slot for Session Handle[%lu] prog_id[%lu]",
            session_handle, program_id));
        return xstatus;
    }

    do
    {
        /* Check for slot already exist */
        if (0 != g_pvr_session_info[slot].no_of_ids)
        {
            PVR_LOG(("PlannerUpdatePropertyInSession: Count[0x%x] slot_prog_id[%lu] prog_id[%lu]",
                count, g_pvr_session_info[slot].prg_content_element[count].prog_id, program_id));

            /* Handle for new prog id if not exist */
            if (g_pvr_session_info[slot].prg_content_element[count].prog_id == DBP_INVALID_PROGRAM_ID)
            {
                g_pvr_session_info[slot].prg_content_element[count].prog_id = program_id;
            }

            /*
             * Check if program id exist and cache the data in the same
             * In close session all property will be updated into db
             */
            if (g_pvr_session_info[slot].prg_content_element[count].prog_id == program_id)
            {
                xstatus = PlannerPopulateContentElement(db_type, content_element,
                    &g_pvr_session_info[slot].prg_content_element[count].content_element);

                break;
            }
        }

        /* Reallocate +PVR_MAX_XTV_PROG_ID if max no. of prog id reached */
        if (((count + 1) >= g_pvr_session_info[slot].no_of_ids))
        {
            xstatus = PlannerReAllocateContentElement(slot);

            if (XSTATUS_OK == xstatus)
            {
                continue;
            }
            else
            {
                break;
            }
        }
        count++;
    } while (count < g_pvr_session_info[slot].no_of_ids);

    PVR_LOG(("PlannerUpdatePropertyInSession: Session Handle[%lu] prog_id[%lu] count[%u] xstatus[%d]",
        session_handle, program_id, count, xstatus));

    return xstatus;
}

static XSTATUS PlannerAddProgram(_in_ XULONG num_of_ids, _in_ XULONG *id)
{
    DBP_CONTENT_PROPERTY *update_prop   = NULL;
    DBP_CONTENT_ELEMENT *update_element = NULL;
    SYSTEM_STATUS sstatus               = DP_API_STATUS_NOT_OK;
    XUSHORT count                       = 0;
    PVR_DECLARE_FUNCTION("PlannerAddProgram");

    do
    {
        if (NULL == (update_element = (DBP_CONTENT_ELEMENT *)DP_Malloc(num_of_ids * sizeof(DBP_CONTENT_ELEMENT))))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("DBP_AddProgram : No memory size[%lu]", (num_of_ids * sizeof(DBP_CONTENT_ELEMENT))));
            break;
        }

        if (NULL == (update_prop = (DBP_CONTENT_PROPERTY *)DP_Malloc(num_of_ids * sizeof(DBP_CONTENT_PROPERTY))))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("DBP_AddProgram : No memory size[%lu]", (num_of_ids * sizeof(DBP_CONTENT_PROPERTY))));
            break;
        }

        memset(update_element, 0x00, (num_of_ids * sizeof(DBP_CONTENT_ELEMENT)));
        memset(update_prop, 0x00, (num_of_ids * sizeof(DBP_CONTENT_PROPERTY)));

        for (count = 0; count < num_of_ids; count++)
        {
            /* Link the properties */
            update_element[count].content_property = &update_prop[count];
            DBP_UPDATE_INT_CONTENT_PROP(update_element[count].content_property,
                EMD_PLANNER_PROP_PROGRAMID,
                id[count], update_element[count].num_of_properties);
        }

        PVR_LOG_INFO1(("PlannerAddProgram : num_of_program_ids[%lu]",
                num_of_ids));
        sstatus = PVRQUERY_AddContent(update_element, num_of_ids);

    } while (FALSE);

    if (update_prop)
        DP_Free(update_prop);

    if (update_element)
        DP_Free(update_element);

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

static XSTATUS PlannerCheckAndAllocateProperty(
                                _in_ DBP_DB_TYPE                db_type,
                                _in_ ULONG                      dbp_prop_id,
                                _in_ DBP_XTV_CONTENT_PROPERTY   *xtv_content_prop,
                                _out_ DBP_CONTENT_PROPERTY      *content_property,
                                _in_  ULONG                     content_property_size,
                                _out_ ULONG                     *update_count)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    XDATA           xdata = {0};
    DVB_EVENT_REF  *event_ref = NULL;
    XLOCATOR_EVENT *xlocator_event = NULL;
    XBOOL           valid_event_id = XTRUE;
    void           *temp = NULL;
    USHORT          length = 0;
    PVRDB_XTV_DATATYPE xtv_datatype = XTV_DATATYPE_INVALID;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    PVRDB_SQL_DATATYPE sql_datatype = SQL_DATATYPE_NONE;
#endif

    PVR_DECLARE_FUNCTION("PlannerCheckAndAllocateProperty");

    do
    {
        *update_count = 0;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
        {
            sql_datatype = DP_DB_GetSQLDataType(db_type, dbp_prop_id);

           if(DP_API_STATUS_OK != (DP_DB_ConvertSqlToXtvDataType(
                sql_datatype, &xtv_datatype)))
            {
                PVR_LOG_ERROR(("DP_DB_ConvertSqlToXtvDataType : \
                        type[%d] not supported",sql_datatype));
                break;
            }
        }
        else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
        {
            xtv_datatype = DP_DB_GetXTVDataType(db_type, dbp_prop_id);
        }

        switch (xtv_datatype)
        {
            case XTV_DATATYPE_LONG:
            case XTV_DATATYPE_NUMBER:
            case XTV_DATATYPE_SHORT:
            case XTV_DATATYPE_BOOL:
            case XTV_DATATYPE_CHAR:
            /* Unique case : Planner E_XCATALOG_PROP_GENRE maps to EMD_PLANNER_PROP_GENRE
                             & EMD_PLANNER_PROP_SUBGENRE */
            if ((PVRDB_DB_TYPE_PLANNER == db_type) && (E_XCATALOG_PROP_GENRE == xtv_content_prop->pvr_property_id))
            {
                content_property->property_value.integer_value =
                    (xtv_content_prop->property_value.integer_value & 0xF0) >> 4;
                content_property->pvr_property_id = EMD_PLANNER_PROP_GENRE;
                xstatus = XSTATUS_OK;
                (*update_count)++;

                content_property++;

                if ((content_property_size - *update_count) > 0)
                {
                    content_property->property_value.integer_value =
                        (xtv_content_prop->property_value.integer_value & 0x0F);
                    content_property->pvr_property_id = EMD_PLANNER_PROP_SUBGENRE;
                    xstatus = XSTATUS_OK;
                    (*update_count)++;
                }
            }
            else
            {
                content_property->property_value.integer_value =
                    xtv_content_prop->property_value.integer_value;
                content_property->pvr_property_id = dbp_prop_id;

                xstatus = XSTATUS_OK;
                (*update_count)++;
            }
            break;

            case XTV_DATATYPE_XI64:
            {
                memcpy(&(content_property->property_value.dbp_xi64),
                    &(xtv_content_prop->property_value.dbp_xi64),
                    sizeof (content_property->property_value.dbp_xi64));
                content_property->pvr_property_id = dbp_prop_id;

                xstatus = XSTATUS_OK;
                (*update_count)++;
            }
            break;

            case XTV_DATATYPE_STRING:
            {
                if (NULL != content_property->property_value.char_value.char_value)
                {
                    DP_Free(content_property->property_value.char_value.char_value);
                    content_property->property_value.char_value.length = 0;
                }

                content_property->pvr_property_id = dbp_prop_id;

                APIStrLen(xtv_content_prop->property_value.char_value.char_value,
                            &length);
                content_property->property_value.char_value.length = (ULONG)length;

                content_property->property_value.char_value.char_value = (UBYTE *)
                    DP_Malloc(content_property->property_value.char_value.length + 1);

                if (content_property->property_value.char_value.char_value)
                {
                    APIStrCpy(content_property->property_value.char_value.char_value,
                                xtv_content_prop->property_value.char_value.char_value);

                    xstatus = XSTATUS_OK;
                    (*update_count)++;
                }
            }
            break;

            case XTV_DATATYPE_DATA:
            {
                if (NULL != content_property->property_value.priv_value.priv_value)
                {
                    DP_Free(content_property->property_value.priv_value.priv_value);
                    content_property->property_value.priv_value.size = 0;
                }

                xdata.data = (XUCHAR *)xtv_content_prop->property_value.priv_value.priv_value;
                xdata.length = (XUSHORT)xtv_content_prop->property_value.priv_value.size;
                content_property->pvr_property_id = dbp_prop_id;

                /* Unique case : Planner */
                if ((PVRDB_DB_TYPE_PLANNER == db_type) && (EMD_PLANNER_PROP_EVENT_REF == dbp_prop_id))
                {
                    event_ref = (DVB_EVENT_REF*)DP_Malloc(sizeof(DVB_EVENT_REF)); /* XTV struct is not converted to event_ref */

                    if (event_ref)
                    {
                        xlocator_event = (XLOCATOR_EVENT *)xdata.data;

                        APIXLocatorEventRead((const XLOCATOR_EVENT *)xlocator_event,
                            &valid_event_id, event_ref);
                        content_property->property_value.priv_value.priv_value = event_ref;
                        content_property->property_value.priv_value.size = sizeof(DVB_EVENT_REF);
                        PVR_LOG(("PlannerCheckAndAllocateProperty: emd prop[%d] xtv prop[%d] address[%p]" \
                            " event_ref[%d, %d, %d, %d]",
                            dbp_prop_id,
                            xtv_content_prop->pvr_property_id,
                            content_property->property_value.priv_value.priv_value,
                            event_ref->event_id, event_ref->service_id, event_ref->transport_stream_id,
                            event_ref->original_network_id));

                        xstatus = XSTATUS_OK;
                        (*update_count)++;
                    }
                }
                else
                {
                    temp = (void *)DP_Malloc(xdata.length);
                    if (temp)
                    {
                        memcpy(temp, xdata.data, xdata.length);
                        content_property->property_value.priv_value.priv_value = temp;
                        content_property->property_value.priv_value.size = xdata.length;
                        xstatus = XSTATUS_OK;
                        (*update_count)++;
                    }
                }
            }
            break;

            default:
                PVR_LOG_INFO1(("PlannerCheckAndAllocateProperty: emd prop[%lu] xtv_type[%d] ",
                    dbp_prop_id,
                    xtv_datatype));
                break;
        }
    }while(FALSE);

    return xstatus;
}

static XSTATUS PlannerPopulateContentElement(DBP_DB_TYPE db_type,
                                            DP_CONTENT_ELEMENT *xtv_content_element,
                                            DP_CONTENT_ELEMENT *content_element)
{
    ULONG   dbp_prop_id = EMD_PLANNER_PROP_MAX;
    ULONG   max_count = 0;
    XULONG  *indx = &content_element->num_of_properties;
    XSTATUS xstatus = XSTATUS_OK;
    XUCHAR  xtv_count = 0;
    XUCHAR  dp_count = 0;
    BOOLEAN is_repeated = FALSE;
    XULONG  update_count = 0;

    PVR_DECLARE_FUNCTION("PlannerPopulateContentElement");

    PVR_LOG(("PlannerPopulateContentElement: num_of_properties[%lu]", xtv_content_element->num_of_properties));
    max_count = DP_DB_GetSchemaPropCount(db_type);

    for (xtv_count = 0;
        (*indx < PVR_MAX_XTV_PROPERTY) && (xtv_count < xtv_content_element->num_of_properties);
         xtv_count++)
    {
        dbp_prop_id = DP_DB_GetPropertyID(db_type, xtv_content_element->content_property[xtv_count].pvr_property_id);

        if (max_count > dbp_prop_id)
        {
            for (dp_count = 0; dp_count < *indx; dp_count++)
            {
                /* If already added overwrite values in existing memory */
                if (content_element->content_property[dp_count].pvr_property_id == dbp_prop_id)
                {
                    is_repeated = TRUE;
                    break;
                }
            }

            xstatus = PlannerCheckAndAllocateProperty(db_type, dbp_prop_id,
                                &(xtv_content_element->content_property[xtv_count]),
                                &(content_element->content_property[dp_count]),
                                (PVR_MAX_XTV_PROPERTY - dp_count),
                                &update_count);

            PVR_LOG(("PlannerPopulateContentElement: dbp_prop_id[%lu] xtv_prop_id[%u] values[%lu]" \
                           "is_repeated[%d] xstatus[%d] *indx[%d]",
                           dbp_prop_id, xtv_content_element->content_property[xtv_count].pvr_property_id,
                           content_element->content_property[dp_count].property_value.integer_value,
                           is_repeated, xstatus, *indx));

            if ((XSTATUS_ERROR != xstatus) && (FALSE == is_repeated))
            {
                /* gracefully handle for xcat properties mapping to multiple DB properties */
                *indx += update_count;
                if (update_count > 1) {
                    dp_count += (update_count - 1);
                }
            }
        }
        else
        {
            PVR_LOG_FATAL(("PlannerPopulateContentElement: Unsupported xtv_prop_id[%lu]",
                xtv_content_element->content_property[xtv_count].pvr_property_id));
        }
    }

    if (PVR_MAX_XTV_PROPERTY <= *indx)
    {
        PVR_LOG_FATAL(("PlannerPopulateContentElement: Unexpectly limit crossed size[%lu]", *indx));
        xstatus = XSTATUS_ERROR;
    }

    return xstatus;
}

static XUCHAR GetNewSlot(_in_ DBP_DB_TYPE db_type)
{
    XUCHAR slot = 0;

    for (slot = 0; slot < PVR_MAX_SESSIONS; slot++)
    {
        if (g_pvr_session_info[slot].session_handle == DBP_INVALID_SESSION_HANDLE)
        {
            break;
        }
    }

    return slot;
}

static XULONG CreateNewSessionHandle(_in_ XUCHAR slot)
{
    static XULONG planner_last_client_handle = 0;
    XULONG handle = DBP_INVALID_SESSION_HANDLE;
    PVR_DECLARE_FUNCTION("CreateNewSessionHandle");

    if ((planner_last_client_handle + 1) == DBP_SESSION_HANDLE_MAX_COUNT)
        planner_last_client_handle = 0;

    DBP_CREATE_PLANNER_SESSION_HANDLE(handle, slot, planner_last_client_handle);

    PVR_LOG(("CreateNewSessionHandle: slot[%d], handle[0x%x]", slot, handle));
    return handle;
}

static XSTATUS AllotSessionSlot(_in_ DBP_DB_TYPE db_type, _out_ XULONG *session_handle)
{
    XSTATUS xstatus = XSTATUS_OK;
    XUCHAR  slot    = PVR_MAX_SESSIONS;
    PVR_DECLARE_FUNCTION("AllotSessionSlot");

    slot = GetNewSlot(db_type);

    if (slot != PVR_MAX_SESSIONS)
    {
        g_pvr_session_info[slot].session_handle = CreateNewSessionHandle(slot);
        g_pvr_session_info[slot].db_type = db_type;
        *session_handle = g_pvr_session_info[slot].session_handle;
    }
    else
    {
        xstatus = XSTATUS_ERROR;
        PVR_LOG_FATAL(("Session is full. Slot not available"));
    }

    return xstatus;
}

static XSTATUS PlannerReAllocateContentElement(_in_ XUCHAR slot)
{
    PROG_CONTENT_ELEMENT *prg_content_element   = NULL;
    XSTATUS xstatus                             = XSTATUS_ERROR;
    XUCHAR no_of_prog                           = 0;
    XCHAR count                                 = 0;

    PVR_DECLARE_FUNCTION("PlannerReAllocateContentElement");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (PVR_MAX_SESSIONS == slot)
        {
            PVR_LOG_FATAL(("PlannerReAllocateContentElement: Invalid slot[0x%x]", slot));
            break;
        }

        /* alloc for new programs */
        no_of_prog = g_pvr_session_info[slot].no_of_ids;
        no_of_prog += PVR_MAX_XTV_PROG_ID;

        prg_content_element = (PROG_CONTENT_ELEMENT *)DP_Malloc(no_of_prog * sizeof(PROG_CONTENT_ELEMENT));

        if (NULL == prg_content_element)
        {
            PVR_LOG_FATAL(("PlannerReAllocateContentElement: Alloc failed no_of_prog[%u] xstatus[%u] prg_content_element[%p]",
                no_of_prog, xstatus, prg_content_element));
            break;
        }

        xstatus = XSTATUS_OK;

        memset(prg_content_element, 0, (no_of_prog * sizeof(PROG_CONTENT_ELEMENT)));

        /* If already prog exist, copy all programs and its properties */
        if (g_pvr_session_info[slot].no_of_ids)
        {
            memcpy(prg_content_element,
                    g_pvr_session_info[slot].prg_content_element,
                    g_pvr_session_info[slot].no_of_ids * sizeof(PROG_CONTENT_ELEMENT));
        }

        /* alloc PVR_MAX_XTV_PROPERTY+ property for new programs */
        for (count = g_pvr_session_info[slot].no_of_ids; (count < no_of_prog); count++)
        {
            /* Private value and Void * is analysed in run time */
            prg_content_element[count].content_element.content_property = (DBP_CONTENT_PROPERTY *)DP_Malloc(
                (PVR_MAX_XTV_PROPERTY * sizeof(DBP_CONTENT_PROPERTY)));

            prg_content_element[count].prog_id = DBP_INVALID_PROGRAM_ID;

            /* Free the newly memory if alloc fails */
            if (NULL == prg_content_element[count].content_element.content_property)
            {
                for (--count; (count >= g_pvr_session_info[slot].no_of_ids); count--)
                {
                    DP_Free(prg_content_element[count].content_element.content_property);
                }

                DP_Free(prg_content_element);
                xstatus = XSTATUS_ERROR;
                break;
            }
            else
            {
                memset(prg_content_element[count].content_element.content_property,
                    0, (PVR_MAX_XTV_PROPERTY * sizeof(DBP_CONTENT_PROPERTY)));
            }
        }

        if (XSTATUS_OK == xstatus)
        {
            /* Prg content and its properties copied into new memory.
             * free only prg content memory and not its properties
             */
            if (g_pvr_session_info[slot].prg_content_element)
                DP_Free(g_pvr_session_info[slot].prg_content_element);

            g_pvr_session_info[slot].no_of_ids = no_of_prog;
            g_pvr_session_info[slot].prg_content_element = prg_content_element;
        }

    }while(FALSE);

    PVR_LOG(("PlannerReAllocateContentElement: no_of_prog[%u] xstatus[%u] prg_content_element[%p]",
        no_of_prog, xstatus, prg_content_element));

    PVR_LOG_FN_EXIT(xstatus);
    return xstatus;
}

static XSTATUS DeAllocateContentElement(_in_ XUCHAR slot)
{
    DBP_CONTENT_ELEMENT *elem   = NULL;
    XSTATUS xstatus             = XSTATUS_ERROR;
    XUCHAR count                = 0;
    XUCHAR no_of_prop           = 0;
    PVRDB_XTV_DATATYPE xtv_datatype = XTV_DATATYPE_INVALID;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    PVRDB_SQL_DATATYPE sql_datatype = SQL_DATATYPE_NONE;
#endif

    PVR_DECLARE_FUNCTION("DeAllocateContentElement");
    PVR_LOG_FN_ENTRY();

    if (PVR_MAX_SESSIONS != slot)
    {
        xstatus = XSTATUS_OK;

        if (g_pvr_session_info[slot].no_of_ids)
        {
            for (count = 0; count < g_pvr_session_info[slot].no_of_ids; count++)
            {
                if (g_pvr_session_info[slot].prg_content_element[count].content_element.content_property)
                {
                    elem = &g_pvr_session_info[slot].prg_content_element[count].content_element;

                    /* Check for dynamically allocated void * and private value memory */
                    for (no_of_prop = 0; no_of_prop < elem->num_of_properties; no_of_prop++)
                    {
                        /* Free buffer for a properties in a program */
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                        if (PVRDB_DB_TYPE_TRANS_SIGNUP == g_pvr_session_info[slot].db_type)
                        {
                            sql_datatype = DP_DB_GetSQLDataType(PVRDB_DB_TYPE_TRANS_SIGNUP,
                                    elem->content_property[no_of_prop].pvr_property_id);
                            if(DP_API_STATUS_OK != (DP_DB_ConvertSqlToXtvDataType(
                                 sql_datatype, &xtv_datatype)))
                             {
                                 PVR_LOG_ERROR(("DP_DB_ConvertSqlToXtvDataType : \
                                         type[%d] not supported",sql_datatype));
                                 continue;
                             }
                        }
                        else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
                        {
                            xtv_datatype = DP_DB_GetXTVDataType(g_pvr_session_info[slot].db_type,
                                elem->content_property[no_of_prop].pvr_property_id);
                        }

                        switch(xtv_datatype)
                        {
                            case XTV_DATATYPE_STRING:
                                if (NULL != elem->content_property[no_of_prop].property_value.char_value.char_value)
                                {
                                    DP_Free(elem->content_property[no_of_prop].property_value.char_value.char_value);
                                }
                                break;

                            case XTV_DATATYPE_DATA:
                                if (NULL != elem->content_property[no_of_prop].property_value.priv_value.priv_value)
                                {
                                    DP_Free(elem->content_property[no_of_prop].property_value.priv_value.priv_value);
                                }
                                break;

                            default:
                                break;
                        }
                    }

                    PVR_LOG(("DeAllocateContentElement: Free content_property[%p] prg_content_element[%p] ",
                        g_pvr_session_info[slot].prg_content_element[count].content_element.content_property,
                        g_pvr_session_info[slot].prg_content_element));
                    /* Free Number of properties in a program */
                    DP_Free(g_pvr_session_info[slot].prg_content_element[count].content_element.content_property);
                }
            }

            /* Free Number of programs */
            if (g_pvr_session_info[slot].prg_content_element)
                DP_Free(g_pvr_session_info[slot].prg_content_element);
        }

        memset(&g_pvr_session_info[slot], 0, sizeof(PVR_SESSION_INFO));
        g_pvr_session_info[slot].session_handle = DBP_INVALID_SESSION_HANDLE;
    }

    PVR_LOG_FN_EXIT(xstatus);
    return xstatus;
}

/***************************************/
/* static function definition-end      */
/***************************************/

/***************************************/
/* external function definitions-start */
/***************************************/

XSTATUS DBP_CreateSession(_in_ DBP_DB_TYPE db_type, _out_ XULONG *session_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL != session_handle)
    {
        /* Get the available slot in active session list */
        xstatus = AllotSessionSlot(db_type, session_handle);
    }

    return xstatus;
}

XSTATUS DBP_CloseSession(_in_ XULONG session_handle, _in_ XBOOL commit)
{
    DBP_DB_TYPE db_type = PVRDB_DB_TYPE_MAX;
    XSTATUS xstatus = XSTATUS_OK;
    XUCHAR slot     = PVR_MAX_SESSIONS;

    PVR_DECLARE_FUNCTION("DBP_CloseSession");
    PVR_LOG(("DBP_CloseSession : session_handle[0x%x] slot[%d] db_type[%d] commit[%d] no_of_ids[%d]",
             session_handle, slot, db_type, commit, g_pvr_session_info[slot].no_of_ids));

    if (DBP_INVALID_SESSION_HANDLE == session_handle)
    {
        PVR_LOG_INFO1(("DBP_CloseSession : handle invalid"));
        return XSTATUS_ERROR;
    }

    slot = DBP_GET_SLOT_INDEX_FROM_SESSION_HANDLE(session_handle);
    db_type = g_pvr_session_info[slot].db_type;

    PVR_LOG(("DBP_CloseSession : session_handle[0x%x] slot[%d] db_type[%d] commit[%d] no_of_ids[%d]",
             session_handle, slot, db_type, commit, g_pvr_session_info[slot].no_of_ids));

    if (PVR_MAX_SESSIONS != slot)
    {
        if (commit)
        {
            xstatus = CloseSession(db_type, session_handle, commit);
        }

        /* Destroy all info */
        xstatus |= DeAllocateContentElement(slot);
    }

    PVR_LOG(("DBP_CloseSession : End xstatus[%u]", xstatus));

#ifdef MOCK_TEST
    MockTestForSignupGetContent();
#endif /*MOCK_TEST*/
    return xstatus;
}

XSTATUS DBP_UpdatePropertyInSession(_in_ XULONG session_handle,
                                    _in_ XULONG id,
                                    _in_ DBP_XTV_CONTENT_ELEMENT *content_element)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("DBP_UpdatePropertyInSession");
    PVR_LOG_INFO1(("DBP_UpdatePropertyInSession : Start"));

    if ((DBP_INVALID_SESSION_HANDLE != session_handle) && (content_element != NULL))
    {
        xstatus = PlannerUpdatePropertyInSession(session_handle,
                                                    id,
                                                    content_element);
    }
    PVR_LOG_INFO1(("DBP_UpdatePropertyInSession : End xstatus[%u]", xstatus));

    return xstatus;
}

#ifdef ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB

XSTATUS DBP_UpdateIndividualProperty(_in_ XULONG program_id,
                                    _in_ DBP_XTV_CONTENT_ELEMENT *xtv_content_element)
{
    DP_CONTENT_PROPERTY    filter_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    DP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DP_CONTENT_PROPERTY    content_property[MAX_NUM_OF_UPDATE_PROPERTIES] = INITIALIZE_DBP_CONTENT_PROPERTY;
    DP_CONTENT_ELEMENT     content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    PVRDB_XTV_DATATYPE     xtv_datatype = XTV_DATATYPE_INVALID;
    ULONG                  dbp_prop_id = EMD_PLANNER_PROP_MAX;
    XULONG                 no_of_properties_updated = 0;
    XSTATUS                xstatus = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("DBP_UpdateIndividualProperty");
    /*
     * Update filter(program id) property.
     */
    filter_prop.pvr_property_id = (ULONG) EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = (ULONG)program_id;

    filter_content_element.content_property = &filter_prop;
    filter_content_element.num_of_properties = 1;

    /*
     * Fill content element from xtv content property.
     */
    content_element.content_property = & content_property;
    dbp_prop_id = DP_DB_GetPropertyID(PVRDB_DB_TYPE_PLANNER, xtv_content_element->content_property->pvr_property_id);

    xstatus = PlannerCheckAndAllocateProperty(PVRDB_DB_TYPE_PLANNER,
                                                dbp_prop_id,
                                                xtv_content_element->content_property,
                                                &content_element.content_property[0],
                                                MAX_NUM_OF_UPDATE_PROPERTIES,
                                                &no_of_properties_updated);

    content_element.num_of_properties = no_of_properties_updated;

    PVR_LOG_INFO1(("DBP_UpdateIndividualProperty pvr_property_id : %d, program_id : %d ,no_of_properties_updated : %d, xstatus : %d\n",
                                    content_element.content_property->pvr_property_id,program_id,no_of_properties_updated,xstatus));

    /*
     * Update the property in PVR DB.
     */

    xstatus = PVRQUERY_UpdateContent(&filter_content_element,&content_element, 1);

    PVR_LOG_INFO1(("DBP_UpdateIndividualProperty : Updated content, xstatus[%u]", xstatus));


    /*
     * Deallocate memory if anything allocated for the xtv property.
     */
    xtv_datatype = DP_DB_GetXTVDataType(PVRDB_DB_TYPE_PLANNER,content_element.content_property->pvr_property_id);

    switch(xtv_datatype)
    {
        case XTV_DATATYPE_STRING:
            if (NULL != content_element.content_property->property_value.char_value.char_value)
            {
                DP_Free(content_element.content_property->property_value.char_value.char_value);
            }
            break;

        case XTV_DATATYPE_DATA:
            if (NULL != content_element.content_property->property_value.priv_value.priv_value)
            {
                DP_Free(content_element.content_property->property_value.priv_value.priv_value);
            }
            break;

        default:
            break;
    }

    PVR_LOG_INFO1(("DBP_UpdateIndividualProperty : Exit xstatus[%u]", xstatus));

    return xstatus;
}

#endif /* ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB */

XSTATUS DBP_AddProgram(_in_ DBP_DB_TYPE db_type, _in_ XULONG num_of_ids, _in_ XULONG *id)
{
    XSTATUS status = XSTATUS_ERROR;
    PVR_DECLARE_FUNCTION("DBP_AddProgram");

    if (NULL != id)
    {
        if (PVRDB_DB_TYPE_SIGNUP == db_type)
        {
            status = SignupAddProgram(*id);
        }
        else if ((PVRDB_DB_TYPE_PLANNER == db_type) && (0 != num_of_ids))
        {
            status = PlannerAddProgram(num_of_ids, id);
        }
#ifdef ENABLE_SYNC_AND_GO
        else if ((PVRDB_DB_TYPE_TRANSCODE == db_type) && (0 != num_of_ids))
        {
            status = TranscodeAddProgram(num_of_ids, id);
        }
#endif
        else
        {
            status = XSTATUS_PARAM_ERROR;
            PVR_LOG_FATAL(("DBP_AddProgram : num_of_ids[%lu]", num_of_ids));
        }
    }
    else
    {
        status = XSTATUS_PARAM_ERROR;
        PVR_LOG_FATAL(("DBP_AddProgram : num_of_program_ids[%lu]", num_of_ids));
    }

    return status;
}

XSTATUS DBP_DeleteProgram(_in_ DBP_DB_TYPE db_type, _in_ XULONG num_of_ids, _in_ XULONG *id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    ULONG prop_id = 0;
    DBP_CONTENT_REQUEST req = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_PROPERTY dbp_content_property[MAX_NUM_OF_UPDATE_PROPERTIES] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    PVR_DECLARE_FUNCTION("DBP_DeleteProgram");

    if ((PVRDB_DB_TYPE_PLANNER == db_type) && (0 != num_of_ids))
    {
        PVR_LOG_INFO1(("DBP_DeleteProgram: calling PVRQUERY_DeleteProgIds num_of_ids[%lu] id[0x%x]", num_of_ids, *id));
        sstatus = PVRQUERY_DeleteProgIds(num_of_ids, id, UPDATE_FROM_XTV);
    }
    else if ((PVRDB_DB_TYPE_SIGNUP  == db_type)
#ifdef ENABLE_SYNC_AND_GO
            || (PVRDB_DB_TYPE_TRANSCODE == db_type)
#endif /* ENABLE_SYNC_AND_GO */
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
                || (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
        )
    {
        req.db_type = db_type;
        req.filter_content.content_property = &dbp_content_property[0];
        sstatus = DP_DB_GetPrimaryPropIDFromTableType(db_type,*id,&prop_id);
        if(sstatus == DP_API_STATUS_OK)
        {
            DBP_UPDATE_INT_CONTENT_PROP(req.filter_content.content_property,
                    prop_id, *id, req.filter_content.num_of_properties);

        PVR_LOG_INFO1(("DBP_DeleteProgram: calling DBP_DeleteTranscodeContent id[0x%x]", *id));
            sstatus = DBP_DeleteContentEx(&req);
        }
    }

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

/* Checks given XTV Catalog property being there in Planner DB */
XBOOL DBP_IsXTVPropertyUpdateSupported(XULONG prop)
{
    return (XBOOL)PVRDB_IsXTVPropertyUpdateSupported((ULONG)prop);
}

/* Adds the data provider client to PSC Server */
static XSTATUS AddXClient(_in_ XUCHAR * xtv_client_name,
                    _out_ XCLIENT_ID *pvr_xtv_client_id)
{
    XCLIENT_ID pvr_xclientid = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus          = XSTATUS_ERROR;
    PVR_DECLARE_FUNCTION("AddXClient");

    PVR_LOG_INFO1(("AddXClient: Xclient name = %s ",xtv_client_name));
    xstatus = XCLIENT_Add(xtv_client_name, &pvr_xclientid);
    PVR_LOG_INFO1(("AddXClient: Xclient add xstatus = %d & pvr_xclientid = %ld", xstatus,pvr_xclientid));

    if (xstatus == XSTATUS_OK)
    {
        *pvr_xtv_client_id = pvr_xclientid;
        PVR_LOG_INFO1(("AddXClient: Xclient add xstatus = %d & pvr_xclientid = %ld", xstatus,pvr_xclientid));
    }
    return xstatus;
}

static XSTATUS OpenXClient(_in_ XCLIENT_NOTIFY_TYPE dp_xtv_client_notification_type,
                    _in_ XCLIENT_notifyFUNC dp_xtv_client_notification_function)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    PVR_DECLARE_FUNCTION("OpenXClient");

    PVR_LOG_INFO1(("OpenXClient: for client Id = %lu, Notify Type = %u, notify func = %u",
                    f_pvr_xtv_client_id, dp_xtv_client_notification_type, dp_xtv_client_notification_function));

    xstatus = XCLIENT_Open(f_pvr_xtv_client_id, dp_xtv_client_notification_type,
                            dp_xtv_client_notification_function);

    PVR_LOG_INFO1(("OpenXClient:XCLIENT_Open xstatus = %d",xstatus));
    return xstatus;
}

/* Deletes the data provider client to PSC Server */
static XSTATUS DeleteXClient(_in_ XCLIENT_ID *pvr_xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_OK;
    PVR_DECLARE_FUNCTION("DeleteXClient");

    if (XCLIENT_ILLEGAL_ID != *pvr_xtv_client_id)
    {
        xstatus = XCLIENT_Delete(*pvr_xtv_client_id);
        PVR_LOG_INFO1(("DeleteXClient: Xclient delete xstatus = %d & f_pvr_xtv_client_id = %ld",
            xstatus,*pvr_xtv_client_id));

        if (xstatus == XSTATUS_OK)
        {
            *pvr_xtv_client_id = XCLIENT_ILLEGAL_ID;
        }
    }
    return xstatus;
}

static XSTATUS CloseXClient(_in_ XCLIENT_ID pvr_xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    PVR_DECLARE_FUNCTION("CloseXClient");

    PVR_LOG_INFO1(("CloseXClient: for client Id = %lu", pvr_xtv_client_id));

    if (XCLIENT_ILLEGAL_ID != pvr_xtv_client_id)
    {
        xstatus = XCLIENT_Close(pvr_xtv_client_id);
    }

    PVR_LOG_INFO1(("CloseXClient:XCLIENT_Close xstatus = %d",xstatus));
    return xstatus;
}


static XSTATUS SetGroupNotificationMask(_in_ XCLIENT_ID dp_xtv_client_id,
                                _in_ XULONG xtv_notification_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    PVR_DECLARE_FUNCTION("SetGroupNotificationMask");

    PVR_LOG_INFO1(("SetGroupNotificationMask: Setting group notfication mask = %lu", xtv_notification_mask));
    xstatus = XCLIENT_SetPropNumber(dp_xtv_client_id,E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,xtv_notification_mask);
    PVR_LOG_INFO1(("SetGroupNotificationMask: XCLIENT_SetPropNumber xstatus = %d",xstatus));

    return xstatus;
}

static XSTATUS PSCServerNotificationClBk(_in_ XCLIENT_ID client_id,
                                  _in_ XCLIENT_notifyParams *notification_payload)
{
    DBP_NOTIFY_PL   *pl = NULL;
    PVR_DECLARE_FUNCTION("PSCServerNotificationClBk");

    pl = (DBP_NOTIFY_PL*)DP_Malloc(sizeof(DBP_NOTIFY_PL));
    if(pl!=NULL)
    {
        memset(pl,0,sizeof(DBP_NOTIFY_PL));

        pl->identifier = notification_payload->identifier;
        pl->reason = notification_payload->reason;
        pl->result.unsigned_val = notification_payload->result.unsigned_val;

        PVR_LOG_INFO1(("PSCServerNotificationClBk: for progid = %lu reason = %lu & extra_data = %lu",
            pl->identifier, pl->reason, pl->result.unsigned_val));

        switch(pl->reason)
        {
            /* CATALOG: Event PVR state notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
            {
                 PVR_LOG_INFO1(("PSCServerNotificationClBk : Notify message reason: %lu",pl->reason));
                 PVRCLIENT_NotifyClients(EVENT_DBP_REC_UPDATED, (void*)pl);
                 break;
            }
            /* CATALOG: Event Reminding state notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
            {
                PVR_LOG_INFO1(("PSCServerNotificationClBk : Notify message reason: %lu",pl->reason));
                PVRCLIENT_NotifyClients(EVENT_DBP_REMAINDER_UPDATED, (void*)pl);
                break;
            }
            /* XSIGNUP: Event signup updated */
            case E_XPUSH_NOTIFY_SIGNUP_UPDATED:
            {
                PVR_LOG_INFO1(("PSCServerNotificationClBk : Notify message reason: %lu",pl->reason));
                PVRCLIENT_NotifyClients(EVENT_DBP_DB_UPDATED, (void*)pl);
                break;
            }
           default:
            {
                PVR_LOG_INFO1(("PSCServerNotificationClBk : Unknown Type Notify message reason %lu",pl->reason));
                break;
            }
        }
        DP_Free(pl);
    }
    return XSTATUS_OK;
}

SYSTEM_STATUS PVRXTVUTIL_InitializeBooking(void)
{
    XSTATUS         xstatus       = XSTATUS_ERROR;
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    XULONG          priority      = 0;

    PVR_DECLARE_FUNCTION("PVRXTVUTIL_InitializeBooking");

    /* Adding data provider as client with data psc */
    xstatus = AddXClient((XUCHAR *) PVR_COMP_NAME, &f_pvr_xtv_client_id);
    if (xstatus == XSTATUS_OK)
    {
        if (f_pvr_xtv_client_id != XCLIENT_ILLEGAL_ID)
        {
            xstatus = OpenXClient(E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                                (XCLIENT_notifyFUNC) PSCServerNotificationClBk);
            PVR_LOG_INFO1(("PVRXTVUTIL_InitializeBooking: OpenXClient : xstatus[%d]", xstatus));

            /*Setting the all priorities with XTV/ PSCLite*/
            xstatus |= SetGroupNotificationMask(f_pvr_xtv_client_id,
                                                PVR_XCLIENT_MSG_GROUP);
            PVR_LOG_INFO1(("PVRXTVUTIL_InitializeBooking: SetGroupNotificationMask : xstatus[%d]", xstatus));

            priority = CLIENT_GetSoftwareDownloadBookingPriority();
            xstatus |= XCLIENT_SetPropNumber(f_pvr_xtv_client_id,E_XCLIENT_PROP_MAX_PRIORITY,priority);
            PVR_LOG_INFO1(("PVRXTVUTIL_InitializeBooking: E_XCLIENT_PROP_MAX_PRIORITY : xstatus[%d]", xstatus));

            priority = CLIENT_GetReviewBufferPriority();
            xstatus |= XCLIENT_SetPropNumber(f_pvr_xtv_client_id,E_XCLIENT_PROP_MIN_PRIORITY,priority);
            PVR_LOG_INFO1(("PVRXTVUTIL_InitializeBooking: E_XCLIENT_PROP_MIN_PRIORITY : xstatus[%d]", xstatus));

            priority = CLIENT_GetUserExplicitEventBookingPriority();
            xstatus |= XCLIENT_SetPropNumber(f_pvr_xtv_client_id,E_XCLIENT_PROP_BOOKING_PRIORITY,priority);
            PVR_LOG_INFO1(("PVRXTVUTIL_InitializeBooking: E_XCLIENT_PROP_BOOKING_PRIORITY : xstatus[%d]", xstatus));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }
    }
    else
    {
      PVR_LOG_INFO1(("PVRXTVUTIL_InitializeBooking: Failed to Add data provider as client to XTV : xstatus[%d]",
                    xstatus));
    }
    PVR_LOG_INFO1(("PVRXTVUTIL_InitializeBooking: xstatus[%d]", xstatus));

    return_status = XSTATUS_TO_SYSTEM_STATUS(xstatus);
    return return_status;
}

SYSTEM_STATUS PVRXTVUTIL_UninitializeBooking(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRXTVUTIL_UninitializeBooking");

    if (XSTATUS_OK != CloseXClient(f_pvr_xtv_client_id))
    {
        PVR_LOG_FATAL(("PVRXTVUTIL_UninitializeBooking: failed in closing XClient"));
    }
    else if (XSTATUS_OK != DeleteXClient(&f_pvr_xtv_client_id))
    {
        PVR_LOG_FATAL(("PVRXTVUTIL_UninitializeBooking: failed in Deleting XClient"));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    return return_status;
}

ULONG PVRXTVUTIL_GetXTVClientID(void)
{
    return (ULONG)f_pvr_xtv_client_id;
}

#ifdef ENABLE_SYNC_AND_GO
static XSTATUS TranscodeAddProgram(_in_ XULONG num_of_ids, _in_ XULONG *trans_prog_id)
{
    DBP_CONTENT_PROPERTY *update_prop   = NULL;
    DBP_CONTENT_ELEMENT *update_element = NULL;
    SYSTEM_STATUS sstatus               = DP_API_STATUS_NOT_OK;
    XUSHORT count                       = 0;

    PVR_DECLARE_FUNCTION("TranscodeAddProgram");

    do
    {
        if ((NULL == trans_prog_id) || (DBP_INVALID_TRANS_ID == *trans_prog_id))
        {
            PVR_LOG_FATAL(("TranscodeAddProgram: Invalid params"));
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (NULL == (update_element = (DBP_CONTENT_ELEMENT *)DP_Malloc(num_of_ids * sizeof(DBP_CONTENT_ELEMENT))))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("TranscodeAddProgram : No memory size[%lu]", (num_of_ids * sizeof(DBP_CONTENT_ELEMENT))));
            break;
        }

        if (NULL == (update_prop = (DBP_CONTENT_PROPERTY *)DP_Malloc(num_of_ids * sizeof(DBP_CONTENT_PROPERTY))))
        {
            sstatus = DP_API_STATUS_NO_MEMORY;
            PVR_LOG_FATAL(("TranscodeAddProgram : No memory size[%lu]", (num_of_ids * sizeof(DBP_CONTENT_PROPERTY))));
            break;
        }

        memset(update_element, 0x00, (num_of_ids * sizeof(DBP_CONTENT_ELEMENT)));
        memset(update_prop, 0x00, (num_of_ids * sizeof(DBP_CONTENT_PROPERTY)));

        for (count = 0; count < num_of_ids; count++)
        {
            /* Link the properties */
            update_element[count].content_property = &update_prop[count];
            DBP_UPDATE_INT_CONTENT_PROP(update_element[count].content_property,
                EMD_TRANSCODE_PROP_TRANSCODEID,
                trans_prog_id[count], update_element[count].num_of_properties);
        }

        PVR_LOG_INFO1(("TranscodeAddProgram : num_of_program_ids[%lu]",
                num_of_ids));
        sstatus = DBP_AddTranscodeContentFromXTV(update_element, num_of_ids);

    } while (FALSE);

    if (update_prop)
        DP_Free(update_prop);

    if (update_element)
        DP_Free(update_element);

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}
#endif /* ENABLE_SYNC_AND_GO */
