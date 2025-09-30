
/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include <string.h>
#include <stdlib.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <http_api.h>
#include <systemutil_thread.h>

#include "cmdc_api_pb.h"
#include "cmdc_encoder_api.h"
#include "cmdc_encode_property.h"
#include "cmdc_internal.h"
#include "cmdc_encoder.h"


extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;


SYSTEM_STATUS CMDC_API_Create_Object(CMDC_API_Request_Handle       request_handle,
                                     CMDC_API_Encode_Object_Handle parentObj_handle,
                                     uint32_t                      prop_id,
                                     uint32_t                      num_objects,
                                     CMDC_API_Encode_Object_Handle *object_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Create_Object");

    if((NULL == object_handle) || \
       ((CMDC_API_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE  == parentObj_handle) || \
       ((CMDC_API_Request_Handle)CMDC_API_INVALID_HANDLE  == request_handle))
    {
        CMDC_LOG_ERROR(("Invalid paramaters passed"));
    }
    else if(CMDC_IntToPtr(CMDC_API_ROOT_OBJECT_HANDLE) == parentObj_handle)
    {
        status = CMDC_CreateRootObject(request_handle, prop_id, num_objects, object_handle);
    }
    else
    {
        status = CMDC_CreateObject(parentObj_handle, prop_id, num_objects, object_handle);
    }

    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_LOG_INFO(("CMDC enode object Handle Successfuly created : %x ", *object_handle));
    }
    else
    {
        CMDC_LOG_ERROR(("CMDC enode object Handle creation Failed"));
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_API_Set_Integer(CMDC_API_Encode_Object_Handle parent_obj_handle,
                                   uint32_t                      prop_id,
                                   uint32_t                      num_elmts,
                                   const uint32_t                *val)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t indx = 0;
    double  *temp_val = NULL;

    CMDC_FN_ENTRY("CMDC_API_Set_Integer");

    if((CMDC_API_INVALID_OBJECT_HANDLE  == parent_obj_handle) || \
       (NULL == val)|| \
       (0 == num_elmts))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        /*For conversion of uint32_t to double as cJSON takes
          number values as double data type.Need to check for endianess
          issue which can occur at time of typecasting.*/
        temp_val = (double *)CMDC_MALLOC(num_elmts * sizeof(double ));
        if(NULL == temp_val)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            status = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            for(indx = 0; indx < num_elmts; indx++)
            {
                temp_val[indx] = (double )val[indx];
            }

            status = CMDC_CreateNumber(parent_obj_handle, prop_id, num_elmts, temp_val);
            if(CMDC_API_STATUS_OK != status)
            {
                CMDC_LOG_ERROR(("CMDC_CreateNumber Failed"));
            }
            CMDC_FREE(temp_val);
        }
    }

    CMDC_FN_EXIT(status);
    return status;

}
SYSTEM_STATUS CMDC_API_Set_Integer64(CMDC_API_Encode_Object_Handle  parent_obj_handle,
                                     uint32_t                       prop_id,
                                     uint32_t                       num_elmts,
                                     const xuint64_t                *val)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t      indx = 0;
    double        *temp_val = NULL;

    CMDC_FN_ENTRY("CMDC_API_Set_Integer64");

    if((CMDC_API_INVALID_OBJECT_HANDLE == parent_obj_handle) || \
       (NULL == val))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        temp_val = (double *)CMDC_MALLOC(num_elmts * sizeof(double));
        if(NULL == temp_val)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            status = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            for(indx = 0; indx < num_elmts; indx++)
            {
                temp_val[indx] = (double)val[indx];
            }

            status = CMDC_CreateNumber(parent_obj_handle, prop_id, num_elmts, temp_val);
            if(CMDC_API_STATUS_OK != status)
            {
                CMDC_LOG_ERROR(("CMDC_CreateNumber Failed"));
            }
            CMDC_FREE(temp_val);
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_API_Set_String(CMDC_API_Encode_Object_Handle parent_obj_handle,
                                  uint32_t                      prop_id,
                                  uint32_t                      num_elmts,
                                  const SYSTEMSTRING_Handle     *str_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Set_String");

    if((CMDC_API_INVALID_OBJECT_HANDLE  == parent_obj_handle) || \
       (NULL == str_handle))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        status = CMDC_CreateString(parent_obj_handle, prop_id, num_elmts, str_handle);
        if(CMDC_API_STATUS_OK != status)
        {
            CMDC_LOG_ERROR(("CMDC_CreateString Failed"));
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_API_Set_Boolean(CMDC_API_Encode_Object_Handle parent_obj_handle,
                                   uint32_t                      prop_id,
                                   uint32_t                      num_elmts,
                                   const CMDC_API_Boolean_Type_t *bool_value)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Set_Boolean");

    if((CMDC_API_INVALID_OBJECT_HANDLE  == parent_obj_handle) || \
       (NULL == bool_value))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        status = CMDC_CreateBoolean(parent_obj_handle, prop_id, num_elmts, (uint8_t*)bool_value);
        if(CMDC_API_STATUS_OK != status)
        {
            CMDC_LOG_ERROR(("CMDC_CreateBoolean Failed"));
        }
    }
    CMDC_FN_EXIT(status);
    return status;
}


