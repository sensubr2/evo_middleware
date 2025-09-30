/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_ENCODER_H
#define _CMDC_ENCODER_H

#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include "system_common.h"

#include "cmdc_api_common.h"
#include "cmdc_encode_property.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* Caution: These values should match with the values in the json parser */
typedef enum
{
    CMDC_ITEM_TYPE_BOOLEAN = 0,
    CMDC_ITEM_TYPE_NULL    = 2,
    CMDC_ITEM_TYPE_NUMBER  = 3,
    CMDC_ITEM_TYPE_STRING  = 4,
    CMDC_ITEM_TYPE_ARRAY   = 5,
    CMDC_ITEM_TYPE_OBJECT  = 6
}CMDC_Item_Type_t;

typedef struct
{
    uint8_t          *string;
    uint32_t         prop_id;
    CMDC_Item_Type_t type;
    uint32_t         isArray;
}CMDC_Encode_Object_t;

/*!< @brief structure representing the entire cmdc_ schema w.r.t the cmdc_ server response */
typedef struct
{
    int32_t              uiObjId;        /*!< @brief Object Id as defined in the cmdc_ api file */
    uint32_t             uiNumProps;     /*!< @brief numberof properties composing this object */
    CMDC_Encode_Object_t *pPropertyList; /*!< @brief list of properties composing this object */
}CMDC_SchemaObj_t;

SYSTEM_STATUS CMDC_AppendDeviceInfo(CMDC_API_Encode_Object_Handle root_handle);

SYSTEM_STATUS CMDC_CreateRootObj(CMDC_API_Request_Handle       request_handle,
                                 CMDC_API_Encode_Object_Handle *out_handle);

SYSTEM_STATUS CMDC_CreateObject(CMDC_API_Encode_Object_Handle parent_handle,
                                uint32_t                      prop_id,
                                uint32_t                      num_elmts,
                                CMDC_API_Encode_Object_Handle *out_handle);

SYSTEM_STATUS CMDC_CreateNumber(CMDC_API_Encode_Object_Handle parent_handle,
                                uint32_t                      prop_id,
                                uint32_t                      num_elmts,
                                const double                  *num_val);

SYSTEM_STATUS CMDC_CreateString(CMDC_API_Encode_Object_Handle parent_handle,
                                uint32_t                      prop_id,
                                uint32_t                      num_elmts,
                                const SYSTEMSTRING_Handle     *str_handle);

SYSTEM_STATUS CMDC_CreateBoolean(CMDC_API_Encode_Object_Handle parent_handle,
                                 uint32_t                      prop_id,
                                 uint32_t                      num_elmts,
                                 const uint8_t                 *value);

SYSTEM_STATUS CMDC_ConvertStringToHandle(const uint8_t       *string,
                                         SYSTEMSTRING_Handle *sysStrHandle);

SYSTEM_STATUS CMDC_CreateRootObject(CMDC_API_Request_Handle       request_handle,
                                    uint32_t                      prop_id,
                                    uint32_t                      num_elmts,
                                    CMDC_API_Encode_Object_Handle *object_handle);


#ifdef __cplusplus
}
#endif

#endif/* _CMDC_ENCODING_H */
