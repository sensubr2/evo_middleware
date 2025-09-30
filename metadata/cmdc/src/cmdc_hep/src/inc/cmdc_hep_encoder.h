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

#ifndef _CMDC_HEP_ENCODING_H
#define _CMDC_HEP_ENCODING_H

#include "cmdc_hep_property.h"
/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* Caution: These values should match with the values in the json parser */
typedef enum
{
    CMDC_HEP_ITEM_TYPE_BOOLEAN = 0,
    CMDC_HEP_ITEM_TYPE_NULL = 2,
    CMDC_HEP_ITEM_TYPE_NUMBER= 3,
    CMDC_HEP_ITEM_TYPE_STRING= 4,
    CMDC_HEP_ITEM_TYPE_ARRAY= 5,
    CMDC_HEP_ITEM_TYPE_OBJECT= 6
}CMDC_HEP_Item_Type_t;

typedef struct
{
    uint8_t              *string;
    uint32_t             prop_id;
    CMDC_HEP_Item_Type_t type;
    uint32_t
            isArray;
}CMDC_HEP_Api_Object_t;


/*!< @brief structure representing the entire cmdc_hep schema w.r.t the cmdc_hep server response */
typedef struct
{
    int32_t                 uiObjId;        /*!< @brief Object Id as defined in the cmdc_hep api file */
    uint32_t                uiNumProps;     /*!< @brief numberof properties composing this object */
    CMDC_HEP_Api_Object_t   *pPropertyList; /*!< @brief list of properties composing this object */
}CMDC_HEP_SchemaObj_t;

SYSTEM_STATUS CMDC_HEP_AppendDeviceInfo( CMDC_HEP_API_ObjectHandle_t root_handle);

SYSTEM_STATUS CMDC_HEP_CreateRootObj(CMDC_HEP_API_RequestHandle_t  request_handle,
                                     CMDC_HEP_API_ObjectHandle_t   *out_handle);

SYSTEM_STATUS CMDC_HEP_CreateObject( CMDC_HEP_API_ObjectHandle_t    parent_handle,
                                     uint32_t                       prop_id,
                                     uint32_t                       num_elmts,
                                     CMDC_HEP_API_ObjectHandle_t    *out_handle);

SYSTEM_STATUS CMDC_HEP_CreateNumber( CMDC_HEP_API_ObjectHandle_t    parent_handle,
                                     uint32_t                       prop_id,
                                     uint32_t                       num_elmts,
                                     const double                   *num_val);

SYSTEM_STATUS CMDC_HEP_CreateString( CMDC_HEP_API_ObjectHandle_t    parent_handle,
                                     uint32_t                       prop_id,
                                     uint32_t                       num_elmts,
                                     const SYSTEMSTRING_Handle      *str_handle);

SYSTEM_STATUS CMDC_HEP_CreateBoolean( CMDC_HEP_API_ObjectHandle_t   parent_handle,
                                      uint32_t                      prop_id,
                                      uint32_t                      num_elmts,
                                      const uint8_t                 *value);

SYSTEM_STATUS CMDC_HEP_ConvertStringToHandle(const uint8_t       *string,
                                             SYSTEMSTRING_Handle *sysStrHandle);

SYSTEM_STATUS CMDC_HEP_CreateRootObject(CMDC_HEP_API_RequestHandle_t request_handle,
                                        uint32_t                       prop_id,
                                        uint32_t                       num_elmts,
                                        CMDC_HEP_API_ObjectHandle_t    *object_handle );


#ifdef __cplusplus
}
#endif

#endif/* _CMDC_HEP_ENCODING_H */
