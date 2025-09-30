/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Media Aggregator
*  Task/Module Name       : Media Aggregator Database Manager
*  File Name              : ma_db_if.c
*  Author                 : Madhusudhan Nagaraju
*  Originated             :
*
*  Description            : This file is API exposed by the MA DB Manager to clients
*
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdio.h>

#include "time.h"
#include "string.h"
#include "stdlib.h"

 /* CMCF Includes */
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "memman.h"
#include "dbengine_api.h"

 /*DB Helper includes */
#include "ma_db_api.h"
#include "ma_db_write_api.h"
#include "ma_db_internal.h"
#include "ma_db_diag.h"
#include "ma_db_init.h"
#include "ma_db_read.h"
#include "ma_db_write.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

MA_DB_STATUS MA_DB_Init(void)
{
    MA_DB_STATUS status;

    MA_DB_FN_ENTRY();

    status = Ma_Db_Init();

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS MA_DB_Term(void)
{
    MA_DB_STATUS status;

    MA_DB_FN_ENTRY();

    status = Ma_Db_Term();

    MA_DB_FN_EXIT(status);

    return status;
}


MA_DB_STATUS MA_DB_Browse(MA_DB_BROWSE_REQUEST_PARAMS* request,
                          MA_DB_RESPONSE* response)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_FN_ENTRY();
    MA_DB_LOG_PARAMS(("request=%p response=%p", request, response));

    /* Ensure that the parameters are valid */
    if ((NULL == request) || (NULL == response))
    {
        MA_DB_LOG_ERROR(("MA_DB_Browse: arguments are NULL"));
        status =  MA_DB_STATUS_INVALID_ARGUMENTS;
    }
    else
    {
        status = Ma_Db_Browse(request, response);
    }

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS MA_DB_Retrieve_Metadata(char *object_id, MA_DB_RESPONSE_HANDLE *resp_handle)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_FN_ENTRY();
    MA_DB_LOG_PARAMS(("object_id=%s resp_handle=%p", object_id, resp_handle));

    /* Ensure that the parameters are valid */
    if ((NULL == object_id) || (NULL == resp_handle)){
        MA_DB_LOG_ERROR(("MA_DB_Retrieve_Metadata: arguments are NULL\n"));
        status =  MA_DB_STATUS_INVALID_ARGUMENTS;
    }
    else
    {
        status = Ma_Db_Retreive_Metadata(object_id, resp_handle);
    }

    MA_DB_FN_EXIT(status);

    return status;

}

MA_DB_STATUS MA_DB_Get_PropertyCount (MA_DB_OBJECT_HANDLE obj_handle,
                                      MA_DB_PROPERTY_ID property_id,
                                      MA_DB_ULONG *property_count)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;

    MA_DB_FN_ENTRY();
    MA_DB_LOG_PARAMS(("obj_handle=%lu property_id=%lu property_count=%p ",
                      obj_handle,property_id,property_count));

    if((property_id != MA_DB_PROPERTY_UNDEF) && (NULL != property_count))
    {
        status = Ma_Db_Get_PropCount(obj_handle, property_id, property_count);
    }

    return status;
}

MA_DB_STATUS MA_DB_Get_Property(MA_DB_OBJECT_HANDLE obj_handle,
                                MA_DB_ULONG indx,
                                MA_DB_ULONG num_of_data,
                                MA_DB_PROPERTY_ID property,
                                MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;

    MA_DB_FN_ENTRY();
    MA_DB_LOG_PARAMS(("obj_handle=%lu indx=%lu num_of_data=%lu property=%u data=%p",
                       obj_handle, indx, num_of_data, property, data));

    if((NULL != data) && (num_of_data > 0))
    {
        status = Ma_Db_Get_Property(obj_handle, indx, num_of_data, property, data);
    }

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS MA_DB_Write(DATA_UTIL_RESPONSE* self, MA_DB_ULONG count)
{
    MA_DB_STATUS status;

    MA_DB_FN_ENTRY();

    if((NULL != self) && (count > 0))
    {
        MA_DB_LOG_PARAMS(("self = %p. count = %lu", self, count));
        status = Ma_Db_Write(self, count);
    }
    else
    {
        status = MA_DB_STATUS_INVALID_ARGUMENTS;
    }

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS MA_DB_Delete(MA_DB_DELETE_INFO *delete_info)
{
    MA_DB_STATUS status;

    MA_DB_FN_ENTRY();

    if (NULL != delete_info)
    {
        status = Ma_Db_Delete(delete_info);
    }
    else
    {
        status = MA_DB_STATUS_INVALID_ARGUMENTS;
    }

    MA_DB_FN_EXIT(status);

    return status;
}


MA_DB_STATUS MA_DB_Destroy_Response(MA_DB_RESPONSE_HANDLE resp_handle)
{
   MA_DB_FN_ENTRY();

   return Ma_Db_DestroyBrowseSession(resp_handle);
}


MA_DB_STATUS MA_DB_Get_ObjectList(MA_DB_OBJ_LIST_REQUEST_INFO *request_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;

    MA_DB_FN_ENTRY();

    MA_DB_LOG_PARAMS(("request_info = %p, request_info->filter_params = %p, request_info->request_count = %lu, \
                       request_info->num_of_filter_params = %lu, request_info->req_indx = %lu",
                      request_info, request_info->filter_params , request_info->request_count ,
                      request_info->num_of_filter_params, request_info->req_indx));

    if((NULL != request_info) && (NULL != request_info->filter_params)
        && (request_info->request_count > 0) && (request_info->num_of_filter_params >0 ))
    {
        status = Ma_Db_Get_Object_list(request_info);
    }

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS MA_DB_Get_ObjectCount(MA_DB_RESPONSE_HANDLE resp_handle,
                                   MA_DB_ULONG *actual_count,
                                   MA_DB_ULONG *total_count)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;

    MA_DB_FN_ENTRY();

    if((NULL != actual_count) && (NULL != total_count))
    {
        status = Ma_Db_Get_ObjCount(resp_handle, actual_count, total_count);
    }

    MA_DB_FN_EXIT(status);

    return status;
}


MA_DB_STATUS MA_DB_Get_ObjectHandles(MA_DB_RESPONSE_HANDLE resp_handle,
                                     MA_DB_ULONG start_index,
                                     MA_DB_ULONG num_of_object_handles,
                                     MA_DB_OBJECT_HANDLE *object_handle_list)
{

    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;

    MA_DB_FN_ENTRY();

    if((NULL != object_handle_list) && (num_of_object_handles >0))
    {
        status = Ma_Db_Get_ObjHandles(resp_handle, start_index,
                                      num_of_object_handles, object_handle_list);
    }

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS MA_DB_Update(MA_DB_UPDATE_INFO *update_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;

    MA_DB_FN_ENTRY();

    if (NULL != update_info)
    {
        status = Ma_Db_Update(update_info);
    }

    MA_DB_FN_EXIT(status);

    return status;
}

