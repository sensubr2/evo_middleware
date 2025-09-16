/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_mock_dp.c
 *       Author       : ShrinivasK,
 *       Created      : 10/20/2014 03:06:39 PM
 *       Originated   :
 *       Description  :
 *
 ******************************************************************************/
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

/* CMCF Includes */
#include "system_common.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"

#include "locator.h"

#include "dp_api.h"
#include "dp_db_planner.h"
#include "service_common.h"

typedef enum _FIND_TYPE
{
    FIND_TYPE_SERVICE_LOCATOR,
    FIND_TYPE_CHANNEL_NUMBER
} FIND_TYPE;

#define MOCK_DBP_CLIENT_HANDLE 12
#define INVALID_DBP_CLIENT_HANDLE 0

SYSTEM_STATUS DBP_AddContent(_in_ DBP_CONTENT_ELEMENT * content_element, _in_ ULONG num_of_programs, _out_ ULONG* prog_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_UpdateContent(_in_ DBP_CONTENT_ELEMENT * filter_content_element, _in_ DBP_CONTENT_ELEMENT * update_content_element, _in_ ULONG num_of_programs)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_DeleteContent(_in_ ULONG program_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_GetNumberPropertiesFromProgID(_in_ ULONG prog_id, _in_ EMD_PLANNER_PROP * pvr_prop_list, _out_ ULONG * int_result_list, _in_out_ USHORT * no_of_properties)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_CreateFilterForProgID(_in_ DBP_CONTENT_ELEMENT * filter_content_element, _in_ DBP_CONTENT_PROPERTY * filter_prop, _in_ ULONG program_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_GetContentProperties(_in_ ULONG prog_id, _in_out_ DBP_CONTENT_ELEMENT * result)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_GetNumberPropertiesByEvtRef(_in_ DVB_EVENT_REF * event_ref, _in_ ULONG time_val, _in_ EMD_PLANNER_PROP * pvr_prop_list, _out_ ULONG * int_result_list, _in_out_ USHORT * no_of_properties)
{
    *no_of_properties = 0;
    return DP_API_STATUS_OK;
}

STATUS DVBEIM_GetSchGridEventInfo(_in_ LOCATOR * evt_loc, _out_ GENRE_SCH_GRID_EVENT * evt_grid_item)
{
    return OK;
}

SYSTEM_STATUS DBP_InsertDVRContent(_in_ DBP_CONTENT_ELEMENT *content_element, _in_ ULONG num_of_contents,
    _out_ ULONG *prog_ids)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_AddItemToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *content_element,
    _in_ ULONG num_of_contents, _in_ ULONG *program_id)
{
    return DP_API_STATUS_OK;
}

STATUS ENGAPIDvbEimGetContentID(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     contentID,
            _in_out_    USHORT *    size)
{
    return OK;
}

SYSTEM_STATUS DBP_UpdateContentToLocalCatalog(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
    _in_ DBP_CONTENT_ELEMENT *update_content_element)
{
    return DP_API_STATUS_OK;
}

STATUS DVBEIM_GetExtendedEventInfo(_in_ LOCATOR *evt_loc,
        _out_ EXTENDED_EVENT_INFO *sch_event_extended_info)
{
    return OK;
}

STATUS SERVICEQUERY_GetEPGServiceInfo(_in_ FIND_TYPE type,
        _in_ LOCATOR *serv_loc, _in_ SERVICE_CHANNEL_NUM *channel_num,
        _in_ BOOLEAN find_nearest_serv, _out_  EPG_SERVICE_INFO *serv_info)
{
    return OK;
}

STATUS ENGAPIDvbEimGetInstanceID(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     instanceID,
            _in_out_    USHORT *    size)
{
    return OK;
}

STATUS ENGAPIDvbSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
                                _in_out_ USHORT *size)
{
    return OK;
}

void DBS_API_GetSITableLoadStatus(
                    uint32_t    table_id,
                    bool *      load_status)
{
    return;
}

/* Retrieve the content list with the content properties - requested by the client */
SYSTEM_STATUS DBP_GetContentCount(_in_ DBP_CONTENT_ELEMENT *filter_content,
                             _out_ ULONG *result_count)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_UpdateDVRContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                   _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                   _in_ ULONG num_of_contents)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_DeleteDVRContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                   UBYTE * filter_str)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_DeleteLocalCatalog(_in_out_ DP_DEL_CONTENT *program_content,
                                     _in_ USHORT num_of_contents)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRDB_AddInt(UBYTE *sql_stmt,EMD_PLANNER_PROP filter_type,
                           LONG filter_value,char * append)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_GetContentPropertiesWhere(_in_out_ DBP_CONTENT_ELEMENT *result,char *where)
{
    return DP_API_STATUS_OK;
}

ULONG DBP_FormatContentQuery(_in_ DBP_CONTENT_ELEMENT *where_props,
                                     _out_ UBYTE *sql_query)
{
    return 0;
}

SYSTEM_STATUS DBP_GetContent(_in_ DBP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result)
{
    return DP_API_STATUS_OK;
}

BOOLEAN LPSCONFIG_GetTDTAvailabilityStatus(void)
{
    return true;
}

