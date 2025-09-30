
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

#include "cmdc_hep_api.h"
#include "cmdc_hep_encoder_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_communication.h"
#include "cmdc_hep_client_registration.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_response.h"
#include "cmdc_hep_req_perf.h"
#include "cmdc_hep_encoder.h"

static double ConvertAsciiToDouble(UBYTE *str);

SYSTEM_STATUS CMDC_HEP_API_Create_RequestHandle(CMDC_HEP_API_ClientHandle_t client_handle,
                                                CMDC_HEP_API_RequestHandle_t *request_handle)
{
    SYSTEM_STATUS                status             = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t lrequest_handle    = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Create_RequestHandle");

    if((NULL == request_handle) ||
       ((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE == client_handle))
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_Create_Request_Handle Invalid Params"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (false == CMDC_HEP_IsInitialized())
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (false == CMDC_HEP_IsClientRegistered(client_handle))
    {
        CMDC_HEP_LOG_ERROR(("Client is not registered"));
    }
    else
    {
        status = CMDC_HEP_RCM_Create_Request_Handle(client_handle, &lrequest_handle);

        if(CMDC_HEP_API_STATUS_OK == status)
        {
            *request_handle = lrequest_handle;
            CMDC_HEP_LOG_INFO(("request_handle = 0x%X successfuly created, client_handle = 0x%X", *request_handle, client_handle));
        }
        else
        {
            status = CMDC_HEP_API_STATUS_FAILED;
            CMDC_HEP_LOG_ERROR(("CMDC_HEP Request Handle creation Failed"));
        }

    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS CMDC_HEP_API_Configure_Request(CMDC_HEP_API_RequestHandle_t request_handle,
                                             CMDC_HEP_API_Config_Parameter_Name_t configPropName,
                                             const void *configPropValue)
{
    SYSTEM_STATUS                status             = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Configure_Request");


    if(((CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE != request_handle) && \
        (CMDC_HEP_API_CONFIG_PARAM_END != configPropName)&& \
        (NULL != configPropValue))
    {
        status = CMDC_HEP_RCM_Request_Configure(request_handle,
                                                configPropName,
                                                (void *)configPropValue);
    }

    if ( CMDC_HEP_API_STATUS_OK != status)
    {
        CMDC_HEP_LOG_ERROR(("Configuring request failed, request_handle = 0x%X", request_handle));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("CCMDC_HEP_RCM_Request_Configure Successfuly configured, request_handle = 0x%X", request_handle));
    }


    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_API_Create_Object(CMDC_HEP_API_RequestHandle_t   request_handle,
                                         CMDC_HEP_API_ObjectHandle_t    parentObj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         CMDC_HEP_API_ObjectHandle_t    *object_handle)
{
    SYSTEM_STATUS                status             = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Create_Object");

    if((NULL == object_handle) || \
       ((CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE == parentObj_handle) || \
       ((CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE == request_handle))
    {
        CMDC_HEP_LOG_ERROR(("Invalid paramaters passed"));
    }
    else if(CMDC_HEP_IntToPtr(CMDC_HEP_API_ROOT_OBJECT_HANDLE) == parentObj_handle)
    {
        status = CMDC_HEP_CreateRootObject(request_handle,
                                           prop_id,
                                           num_elmts,
                                           object_handle);
    }
    else
    {
        status = CMDC_HEP_CreateObject(parentObj_handle,
                                       prop_id,
                                       num_elmts,
                                       object_handle);
    }

    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP enode object Handle Successfuly created : %x ", *object_handle));
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP enode object Handle creation Failed"));
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
SYSTEM_STATUS CMDC_HEP_API_Set_Integer( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const uint32_t                 *val)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t indx = 0;
    double  *temp_val = NULL;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Set_Integer");

    if(((CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE == parent_obj_handle) || \
       (NULL == val)|| \
       (0 == num_elmts))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        /*For conversion of uint32_t to double as cJSON takes
          number values as double data type.Need to check for endianess
          issue which can occur at time of typecasting.*/
        temp_val = (double *)CMDC_HEP_MALLOC(num_elmts*sizeof(double ));
        for(indx = 0; indx < num_elmts; indx++)
        {
            temp_val[indx] = (double )val[indx];
        }
        status = CMDC_HEP_CreateNumber(parent_obj_handle,
                                       prop_id,
                                       num_elmts,
                                       temp_val);
    }

    /*if the num_val has been given succesfully passed to cJSON,
    free the temp memory allocated for inside HEP.*/
    if(temp_val != NULL)
    {
      CMDC_HEP_FREE(temp_val);
    }
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP enode Number Successfuly done"));
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP enode Number Failed"));
    }

    CMDC_HEP_FN_EXIT(status);
    return status;

}
SYSTEM_STATUS CMDC_HEP_API_Set_Decimal( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const uint8_t                   *val)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t indx = 0;
    double price = 0.0;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Set_Decimal");

    if(((CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE == parent_obj_handle) || \
       (NULL == val)|| \
       (0 == num_elmts) || (num_elmts > 1))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        price = ConvertAsciiToDouble(val);
        status = CMDC_HEP_CreateNumber(parent_obj_handle,
                                       prop_id,
                                       num_elmts,
                                       &price);
    }

    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP encode double number Successfuly done"));
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP encode double number Failed"));
    }

    CMDC_HEP_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS CMDC_HEP_API_Set_Integer64( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const xuint64_t                *val)
{
    SYSTEM_STATUS                status             = CMDC_HEP_API_STATUS_FAILED;
    uint32_t indx = 0;
    double  *temp_val = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Set_Integer");

    if(((CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE == parent_obj_handle) || \
       (NULL == val))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {
        temp_val = (double *)CMDC_HEP_MALLOC(num_elmts*sizeof(double ));
        for(indx = 0; indx < num_elmts; indx++)
        {
            temp_val[indx] = (double )val[indx];
        }
        status = CMDC_HEP_CreateNumber(parent_obj_handle,
                                       prop_id,
                                       num_elmts,
                                       temp_val);
    }
    /*if the num_val has been given succesfully passed to cJSON,
      free the temp memory allocated for inside HEP.*/
      if(temp_val != NULL)
      {
          CMDC_HEP_FREE(temp_val);
      }
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP enode Number Successfuly done"));

    }
    else
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP enode Number Failed"));
    }

    CMDC_HEP_FN_EXIT(status);
    return status;

}
SYSTEM_STATUS CMDC_HEP_API_Set_String( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const SYSTEMSTRING_Handle      *str_handle)
{
    SYSTEM_STATUS                status             = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Set_String");

    if(((CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE == parent_obj_handle) || \
       (NULL == str_handle))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {

        status = CMDC_HEP_CreateString(parent_obj_handle,
                                       prop_id,
                                       num_elmts,
                                       str_handle);
    }

    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP enode Number Successfuly done"));
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP enode Number Failed"));
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
SYSTEM_STATUS CMDC_HEP_API_Set_Boolean( CMDC_HEP_API_ObjectHandle_t      parent_obj_handle,
                                        uint32_t                         prop_id,
                                        uint32_t                         num_elmts,
                                        const CMDC_HEP_API_BooleanType_t *bool_value)
{
    SYSTEM_STATUS                status             = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Set_Boolean");
#if 0
    if(((CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE == parent_obj_handle) || \
       (NULL == bool_value))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
    }
    else
    {

        status = CMDC_HEP_CreateBoolean(parent_obj_handle,
                                        prop_id,
                                        num_elmts,
                                        (uint8_t*)bool_value);
    }

    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP enode Number Successfuly done"));
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP enode Number Failed"));
    }
#endif
    CMDC_HEP_FN_EXIT(status);
    return status;
}



/*******************************************************************************
 *
 *  Function Name : ConvertAsciiToDouble
 *  Description   : This function is the custom implementation of atof for double.
 *  Parameters    : string to be converted to double.
 *
 *  Changes       :
 *  Returns       : double    Status. 0 if OK.
 *
 ******************************************************************************/
static double ConvertAsciiToDouble(uint8_t *str)
{
    double          integer_part        = 0;
    double          fraction_part       = 0;
    ULONG           divisor_fraction    = 1;
    ULONG           sign                = 1;
    BOOLEAN         is_fraction         = FALSE;

    if (!str || !*str)
        return 0;

    if (*str == '-')
    {
        ++str;
        sign = -1;
    }
    else if (*str == '+')
    {
        ++str;
    }
    while (*str != '\0')
    {
        if (*str >= '0' && *str <= '9')
        {
            if (is_fraction)
            {
                /*See how are we converting a character to integer*/
                fraction_part = fraction_part*10 + (*str - '0');
                divisor_fraction *= 10;
            }
            else
            {
                integer_part = integer_part*10 + (*str - '0');
            }
        }
        else if (*str == '.')
        {
            if (is_fraction)
                return sign * (integer_part + fraction_part/divisor_fraction);
            else
                is_fraction = TRUE;
        }
        else
        {
            return sign * (integer_part + fraction_part/divisor_fraction);
        }
        ++str;
    }
    return sign * (integer_part + fraction_part/divisor_fraction);
}


