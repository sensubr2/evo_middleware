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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Utitlity Module for Planner DB access               *
*  File Name           :  pvrqueryutil.c
*  Author              :
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide Utitlity for DB access         *
*                      :                                                      *
*                                                                             *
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

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "sqlite3.h"
#include "locator.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "dp_mdm.h"

/* Internal Includes */
#include "dp_internal.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "pvr_internal.h"

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_db.h"
#include "pvr_access.h"
#include "dp_db_util.h"
#include "pvrqueryutil.h"
#include "pvrquery.h"
#include "pvrxctlg.h"


#define COMPUTE_BOOLEAN(DATA, VALUE, MASK)  if (VALUE)  \
                                            {   \
                                                DATA |= MASK;    \
                                            }   \
                                            else    \
                                            {   \
                                                DATA &= (~MASK); \
                                            }   \

#define SET_MASK(DATA, MASK)    DATA |= MASK


/*lint -e613*/ /* To avoid Possible use of null pointer warning which is not valids*/
/* This function should be removed and rather DBP_GetContent to be used */
SYSTEM_STATUS DBP_GetProgramIDFromEventRef(_in_ DVB_EVENT_REF *event_ref,
                                            _in_ ULONG time_val,
                                            _in_ BOOLEAN use_start_time,
                                            _out_ ULONG *program_id,
                                            _out_ BOOLEAN *is_rb)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id[2] = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[3] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[2] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    PVR_DECLARE_FUNCTION("DBP_GetProgramIDFromEventRef");
    if (program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        pvr_prop_id[0] = EMD_PLANNER_PROP_PROGRAMID;
        pvr_prop_id[1] = EMD_PLANNER_PROP_IS_REVIEW_BUFFER;
        content_request.content_req_prop.num_props = 2;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];

        DBP_UPDATE_PRIV_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_EVENT_REF, event_ref, sizeof(DVB_EVENT_REF),
            content_request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_IS_DELETED, FALSE,
            content_request.filter_content.num_of_properties);

        if (TRUE == use_start_time)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
                EMD_PLANNER_PROP_EVENT_START_TIME, time_val,
                content_request.filter_content.num_of_properties);
        }

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop[0].integer_value = program_id;
        ppvr_result_prop[1].integer_value = (ULONG *)is_rb;
        content_result.content_res_props = &ppvr_result_prop[0];

        /* Find the Program ID by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);
        PVR_LOG_INFO1(("program_id[%lu] status[0x%x]", *program_id, status));
    }

    return status;
}

#ifdef FEATURE_VOD_DLD_SUPPORT
SYSTEM_STATUS PVRQUERY_Util_GetProgramIDFromContentInstanceId (
                                        _in_ UBYTE* content_instance_id, _out_ ULONG *program_id)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    ULONG content_instance_id_len = 0;
    UBYTE           filter_stmt[PVR_QUERY_SIZE_128] = {0};
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[2] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    PVR_DECLARE_FUNCTION("PVRQUERY_Util_GetProgramIDFromContentInstanceId");

    if (program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        content_instance_id_len = strlen((const char*)content_instance_id);

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        pvr_prop_id = EMD_PLANNER_PROP_PROGRAMID;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Initialize the filter properties */
        filter_content_element.content_property = &ppvr_property[0];
        filter_content_element.num_of_properties = 0;
        DBP_UPDATE_CHAR_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_INSTANCE_ID, content_instance_id, content_instance_id_len,
            filter_content_element.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_IS_DELETED, FALSE,
            filter_content_element.num_of_properties);

        DBP_FormatWhereQueryUsingSingleConjunction(&filter_content_element,
                                (UBYTE *)SQL_AND,
                                &filter_stmt[0]);

        content_request.filter_str = &filter_stmt[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;

        /* Find the Program ID by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);
        PVR_LOG_INFO1(("program_id[%lu] status[0x%x]", *program_id, status));
    }

    return status;
}
#endif

SYSTEM_STATUS PVRQUERY_Util_GetProgramIDFromIPProgramID(
                                        _in_ ULONG catalogue_id,
                                        _in_ ULONG programme_id,
                                        _in_ ULONG group_programme_id,
                                        _out_ ULONG *program_id)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    UBYTE           filter_stmt[PVR_QUERY_SIZE_128] = {0};
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP    pvr_prop_id = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[4] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    PVR_DECLARE_FUNCTION("PVRQUERY_Util_GetProgramIDFromIPProgramID");
    if (program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        pvr_prop_id = EMD_PLANNER_PROP_PROGRAMID;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Initialize the filter properties */
        filter_content_element.content_property = &ppvr_property[0];
        filter_content_element.num_of_properties = 0;
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_CATALOGUE_ID, catalogue_id,
            filter_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_IP_PROGRAM_ID, programme_id,
            filter_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_GROUP_PROGRAMME_ID, group_programme_id,
            filter_content_element.num_of_properties);
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_IS_DELETED, FALSE,
            filter_content_element.num_of_properties);

        DBP_FormatWhereQueryUsingSingleConjunction(&filter_content_element,
                                (UBYTE *)SQL_AND,
                                &filter_stmt[0]);

        content_request.filter_str = &filter_stmt[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;

        /* Find the Program ID by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);
        PVR_LOG_INFO1(("program_id[%lu] status[0x%x]", *program_id, status));
    }

    return status;
}

SYSTEM_STATUS DBP_SetValueForProgID(_in_ ULONG program_id,
                                    _in_ DBP_CONTENT_PROPERTY *update_prop)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    PVR_DECLARE_FUNCTION("DBP_SetValueForProgID");
    PVR_LOG_INFO1(("DBP_SetValueForProgID"));

    /* Fill Filter properties */
    DP_DB_CreateFilterForProgID(PVRDB_DB_TYPE_PLANNER, &filter_content_element, &filter_prop[0], program_id);

    /* Link the properties */
    update_content_element.content_property = update_prop;
    update_content_element.num_of_properties = 1;

    /* Update the content with the list of properties */
    sstatus = DBP_UpdateContent(&filter_content_element,
                                     &update_content_element, 1);


    PVR_LOG_INFO1(("DBP_SetValueForProgID: status[%d] prog_ID[%lu] update_prop.id[%u]",
        sstatus, program_id, update_prop->pvr_property_id));

    return sstatus;
}

SYSTEM_STATUS DBP_GetNumberPropertiesByEvtRef(
                                            _in_ DVB_EVENT_REF *event_ref,
                                            _in_ ULONG time_val,
                                            _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                            _out_ ULONG *int_result_list,
                                            _in_out_ USHORT *no_of_properties)
{
    return PVRQUERY_Util_GetNumberPropertiesByEvtRef(event_ref,
            time_val, pvr_prop_list, int_result_list, no_of_properties, UPDATE_FROM_APP);
}

SYSTEM_STATUS DBP_GetNumberPropertiesByEvtRefForSFRB(
                                            _in_ DVB_EVENT_REF *event_ref,
                                            _in_ ULONG time_val,
                                            _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                            _out_ ULONG *int_result_list,
                                            _in_out_ USHORT *no_of_properties)
{
    return PVRQUERY_Util_GetNumberPropertiesByEvtRefForSFRB(event_ref,
            time_val, pvr_prop_list, int_result_list, no_of_properties, UPDATE_FROM_APP);
}


SYSTEM_STATUS PVRQUERY_Util_GetNumberPropertiesFromProgID(
                                                _in_ ULONG prog_id,
                                                _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                                _out_ ULONG *int_result_list,
                                                _in_out_ USHORT *no_of_properties,
                                                _in_ ULONG update_type)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[PVR_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    USHORT                      indx, offset = 0;

    do
    {
        if ((DBP_INVALID_PROGRAM_ID == prog_id) ||
            (NULL == pvr_prop_list) ||
            (NULL == int_result_list) ||
            (0 == *no_of_properties) ||
            (PVR_MAX_NO_OF_UPDATE_PROP < *no_of_properties))
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = *no_of_properties;
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Initialize the filter properties */
        ppvr_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        ppvr_property[0].property_value.integer_value = prog_id;

        content_request.filter_content.num_of_properties = 1;
        content_request.filter_content.content_property = &ppvr_property[0];

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Assign properties memory */
        for (indx = 0; indx < *no_of_properties; indx++)
        {
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &int_result_list[indx],
                offset);
        }

        content_result.content_res_props = &ppvr_result_prop[0];

        if (UPDATE_FROM_APP == update_type)
            status = DBP_GetContent(&content_request, &content_result);
        else
            status = PVRQUERY_GetContent(&content_request, &content_result);

        *no_of_properties  = content_result.num_of_results_filled;

    }while (FALSE);

    return status;
}

SYSTEM_STATUS PVRQUERY_Util_GetNumberPropertiesByEvtRef(
                                            _in_ DVB_EVENT_REF *event_ref,
                                            _in_ ULONG time_val,
                                            _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                            _out_ ULONG *int_result_list,
                                            _in_out_ USHORT *no_of_properties,
                                            _in_ ULONG update_type)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[5] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[PVR_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    USHORT                      indx, offset = 0;

    do
    {
        if ((NULL == event_ref) ||
            (NULL == pvr_prop_list) ||
            (NULL == int_result_list) ||
            (0 == *no_of_properties) ||
            (PVR_MAX_NO_OF_UPDATE_PROP < *no_of_properties))
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = *no_of_properties;
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];

        DBP_UPDATE_PRIV_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_EVENT_REF, event_ref, sizeof(DVB_EVENT_REF),
            content_request.filter_content.num_of_properties);

        if (time_val)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
                EMD_PLANNER_PROP_EVENT_START_TIME, time_val,
                content_request.filter_content.num_of_properties);
        }

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_TEMP_BOOKED, FALSE,
            content_request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_IS_SHOW, TRUE,
            content_request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_IS_DELETED, FALSE,
            content_request.filter_content.num_of_properties);

        content_request.num_of_req_results = 1;

        /* Assign properties memory */
        for (indx = 0; indx < *no_of_properties; indx++)
        {
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &int_result_list[indx],
                offset);
        }

        content_result.content_res_props = &ppvr_result_prop[0];

        if (UPDATE_FROM_APP == update_type)
            status = DBP_GetContent(&content_request, &content_result);
        else
            status = PVRQUERY_GetContent(&content_request, &content_result);

        *no_of_properties  = content_result.num_of_results_filled;

    }while (FALSE);

    return status;
}

SYSTEM_STATUS PVRQUERY_Util_GetNumberPropertiesByEvtRefForSFRB(
                                            _in_ DVB_EVENT_REF *event_ref,
                                            _in_ ULONG time_val,
                                            _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                            _out_ ULONG *int_result_list,
                                            _in_out_ USHORT *no_of_properties,
                                            _in_ ULONG update_type)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[5] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[PVR_MAX_NO_OF_UPDATE_PROP] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    USHORT                      indx, offset = 0;

    do
    {
        if ((NULL == event_ref) ||
            (NULL == pvr_prop_list) ||
            (NULL == int_result_list) ||
            (0 == *no_of_properties) ||
            (PVR_MAX_NO_OF_UPDATE_PROP < *no_of_properties))
        {
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = *no_of_properties;
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];

        DBP_UPDATE_PRIV_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_EVENT_REF, event_ref, sizeof(DVB_EVENT_REF),
            content_request.filter_content.num_of_properties);

        if (time_val)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
                EMD_PLANNER_PROP_EVENT_START_TIME, time_val,
                content_request.filter_content.num_of_properties);
        }

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_TEMP_BOOKED, FALSE,
            content_request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
            EMD_PLANNER_PROP_IS_DELETED, FALSE,
            content_request.filter_content.num_of_properties);

        content_request.num_of_req_results = 1;

        /* Assign properties memory */
        for (indx = 0; indx < *no_of_properties; indx++)
        {
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &int_result_list[indx],
                offset);
        }

        content_result.content_res_props = &ppvr_result_prop[0];

        if (UPDATE_FROM_APP == update_type)
            status = DBP_GetContent(&content_request, &content_result);
        else
            status = PVRQUERY_GetContent(&content_request, &content_result);

        *no_of_properties  = content_result.num_of_results_filled;

    }while (FALSE);

    return status;
}
SYSTEM_STATUS PVRQUERY_Util_GetPlannerProgramIDFromIPProgramID(
                                        _in_ ULONG programme_id,
                                        _out_ ULONG *program_id)
{
    SYSTEM_STATUS               status          = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id     = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    PVR_DECLARE_FUNCTION("PVRQUERY_Util_GetPlannerProgramIDFromIPProgramID");
    if (program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        pvr_prop_id = EMD_PLANNER_PROP_PROGRAMID;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Initialize the filter properties */
        filter_content_element.content_property = &ppvr_property[0];
        filter_content_element.num_of_properties = 0;
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_IP_PROGRAM_ID, programme_id,
            filter_content_element.num_of_properties);

        content_request.filter_content = filter_content_element;

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;

        /* Find the Program ID by providing Locator and Start time */
        status = DBP_GetContent(&content_request, &content_result);
        PVR_LOG_INFO1(("program_id[%lu] status[0x%x]", *program_id, status));
    }

    return status;
}

/******************************************************************************
 *  Function Name : PVRQUERY_Util_PopulateBookingDetails
 *****************************************************************************/
 /*!
 *  \brief      : Creates ICD148 style Booking Details

 *  \param[in]  : is_remind,is_record,is_manual,is_download,is_auto_tune,booking_type
 *  \param[in]  : BookingType,BookingBaseType,BookingSource
 *
 *  \return     : Returns the bit is enabled/disabled
 *
 *****************************************************************************/

SYSTEM_STATUS PVRQUERY_Util_PopulateBookingDetails(
                                     _in_   XBOOL               is_remind,
                                     _in_   XBOOL               is_record,
                                     _in_   XBOOL               is_manual,
                                     _in_   XBOOL               is_download,
                                     _in_   XBOOL               is_auto_tune,
                                     _in_   DBP_BOOKING_TYPE    booking_type,
                                     _out_  DBP_BOOKING_DETAILS *booking_details)
{
    SYSTEM_STATUS ret_status = OK;

    PVR_DECLARE_FUNCTION("PVRQUERY_Util_PopulateBookingDetails");

    if(booking_details == NULL)
    {
        PVR_LOG_ERROR(("PVRQUERY_Util_PopulateBookingDetails: Invalid input arguments"));
        return  NOT_OK;
    }

    PVR_LOG_INFO1(("PVRQUERY_Util_PopulateBookingDetails : booking_type : %u, is_record : %d, \
                is_remind : %d, is_manual : %d, is_download : %d, is_auto_tune : %d\n",
                booking_type, is_record, is_remind, is_manual, is_download, is_auto_tune));

    if(is_manual)
    {
        booking_details->booking_type = DBP_BOOKING_PRI_TYPE_RECORD;
        booking_details->base_type = DBP_BOOKING_BASE_TYPE_TIMER;

        if(booking_type & DBP_BOOKING_TYPE_RECURRING)
        {
            booking_details->booking_source = DBP_BOOKING_SOURCE_TIME_BASED_SIGNUP;
        }
        else
        {
            booking_details->booking_source = DBP_BOOKING_SOURCE_USER;
        }
    }
    else if (is_download || is_remind)
    {
        if(is_download)
        {
            booking_details->booking_type = DBP_BOOKING_PRI_TYPE_DOWNLOAD;
            booking_details->base_type = DBP_BOOKING_BASE_TYPE_DOWNLOAD;
        }
        else if(is_remind)
        {
            booking_details->booking_type = DBP_BOOKING_PRI_TYPE_REMINDER;
            if (is_auto_tune)
            {
                booking_details->base_type = DBP_BOOKING_BASE_TYPE_AUTOTUNE;
            }
            else
            {
                booking_details->base_type = DBP_BOOKING_BASE_TYPE_EPG;
            }
        }

        if(booking_type & DBP_BOOKING_TYPE_REMBOOK)
        {
            booking_details->booking_source = DBP_BOOKING_SOURCE_REMOTE;
        }
        else
        {
            booking_details->booking_source = DBP_BOOKING_SOURCE_USER;
        }
    }
    else if(booking_type & DBP_BOOKING_TYPE_PUSH)
    {
        booking_details->booking_type = DBP_BOOKING_PRI_TYPE_RECORD;
        booking_details->base_type = DBP_BOOKING_BASE_TYPE_EPG;
        booking_details->booking_source = DBP_BOOKING_SOURCE_PUSH_SIGNUP;
    }
    else if(is_record)
    {
        booking_details->booking_type = DBP_BOOKING_PRI_TYPE_RECORD;
        booking_details->base_type = DBP_BOOKING_BASE_TYPE_EPG;
        if(booking_type & DBP_BOOKING_TYPE_SERIES)
        {
            booking_details->booking_source = DBP_BOOKING_SOURCE_SERIES_SIGNUP;
        }
        else if(booking_type & DBP_BOOKING_TYPE_REMBOOK)
        {
            booking_details->booking_source = DBP_BOOKING_SOURCE_REMOTE;
        }
        else
        {
            booking_details->booking_source = DBP_BOOKING_SOURCE_USER;
        }
    }
    else
    {
        PVR_LOG_ERROR(("PVRQUERY_Util_PopulateBookingDetails: Cannot map to a type"));
        ret_status = NOT_OK;
    }

    return ret_status;
}

/******************************************************************************
 *  Function Name : PVRQUERY_Util_ConvertXTVEventStatus
 *****************************************************************************/
 /*!
 *  \brief      : Creates ICD148 style Booking Details

 *  \param[in]  : is_remind,is_record,is_manual,is_download,is_auto_tune,booking_type
 *  \param[in]  : BookingType,BookingBaseType,BookingSource
 *
 *  \return     : Returns the bit is enabled/disabled
 *
 *****************************************************************************/

SYSTEM_STATUS PVRQUERY_Util_ConvertXTVEventStatus(
                                     _in_   ULONG xtv_event_status,
                                     _out_  ULONG *mapped_status)
{
    SYSTEM_STATUS ret_status = OK;

    PVR_DECLARE_FUNCTION("PVRQUERY_Util_ConvertXTVEventStatus");

    if(mapped_status == NULL)
    {
        PVR_LOG_ERROR(("PVRQUERY_Util_ConvertXTVEventStatus: Invalid input arguments"));
        return  NOT_OK;
    }

    PVR_LOG_INFO1(("PVRQUERY_Util_ConvertXTVEventStatus : xtv_event_status : %u",
                xtv_event_status));

    switch(xtv_event_status)
    {
        case E_XEVENT_STAT_ILLEGAL:
            *mapped_status = (ULONG)E_XREMINDER_BOOKING_STATUS_ILLEGAL;
            break;

        case E_XEVENT_STAT_REMIND:
            *mapped_status = (ULONG)E_XREMINDER_BOOKING_STATUS_TO_REMIND;
            break;

        case E_XEVENT_STAT_REMINDED:
            *mapped_status = (ULONG)E_XREMINDER_BOOKING_STATUS_REMINDED;
            break;

        case E_XEVENT_REMIND_STAT_FAILED:
            *mapped_status = (ULONG)E_XREMINDER_BOOKING_STATUS_LAST;
            break;

        default:
            PVR_LOG_WARN(("PVRQUERY_Util_ConvertXTVEventStatus : Unknown xtv_event_status : %u",
                        xtv_event_status));
            ret_status = NOT_OK;
            break;
    }

    return ret_status;
}

