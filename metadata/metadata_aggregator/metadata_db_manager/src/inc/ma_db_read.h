/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#ifndef _MA_DB_READ_H
#define _MA_DB_READ_H

#include "dbengine_api.h"
#include "ma_db.h"

typedef MA_DB_STATUS (*BrowseReqHandler)(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                         MA_DB_BROWSE_SESSION *browse_session);

typedef MA_DB_STATUS (*BrowseMetadatahandler)(char *obj_id,
                                              MA_DB_BROWSE_SESSION *browse_session);

typedef struct
{
    char *container_id;
    BrowseReqHandler handler;
}MA_DB_BROWSE_HANDLER;

typedef struct
{
    char *container_id;
    BrowseMetadatahandler handler;
}MA_DB_BROWSE_METADATA_HANDLER;

typedef struct
{
    MA_DB_OBJECT_TYPE obj_type;
    MA_DB_TABLE_TYPE table_type;
}MA_DB_OBJ_TYPE_MAP;

typedef struct
{
    MA_DB_TABLE_INFO *table_info;
    DBENGINE_API_Callback db_callback;
    MA_DB_ULONG total_count;
    MA_DB_ULONG request_count;
}MA_DB_OBJ_LIST_REQ_PARAMS;

MA_DB_STATUS Ma_Db_Browse(MA_DB_BROWSE_REQUEST_PARAMS* request,
                          MA_DB_RESPONSE* response);

MA_DB_STATUS Ma_Db_DestroyBrowseSession(MA_DB_RESPONSE_HANDLE session_handle);

MA_DB_STATUS Ma_Db_Retreive_Metadata(char *object_id, MA_DB_RESPONSE_HANDLE *resp_handle);

MA_DB_STATUS Ma_Db_Get_PropCount (MA_DB_OBJECT_HANDLE obj_handle,
                                  MA_DB_PROPERTY_ID property_id,
                                  MA_DB_ULONG *property_count);

MA_DB_STATUS Ma_Db_Get_Property(MA_DB_OBJECT_HANDLE obj_handle,
                                MA_DB_ULONG index,
                                MA_DB_ULONG num_of_data,
                                MA_DB_PROPERTY_ID property,
                                MA_DB_REQUESTED_DATA *data);

MA_DB_STATUS Ma_Db_Get_Object_list(MA_DB_OBJ_LIST_REQUEST_INFO *request_info);

MA_DB_STATUS Ma_Db_Get_ObjCount(MA_DB_RESPONSE_HANDLE resp_handle,
                                MA_DB_ULONG *actual_count,
                                MA_DB_ULONG *total_count);

MA_DB_STATUS Ma_Db_Get_ObjHandles(MA_DB_RESPONSE_HANDLE resp_handle,
                                  MA_DB_ULONG start_index,
                                  MA_DB_ULONG num_of_object_handles,
                                  MA_DB_OBJECT_HANDLE *object_handle_list);


#endif

