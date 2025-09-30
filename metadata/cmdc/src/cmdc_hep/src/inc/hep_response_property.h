
/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _HEP_RESPONSE_PROPERTY_H
#define _HEP_RESPONSE_PROPERTY_H

typedef enum _HEP_CopyToClientValue
{
    CMDC_HEP_TYPE_NOT_DEFINED,                  /*0 - UNDEFINED */
    CMDC_HEP_TYPE_BOOL,                         /*1 - BOOL */
    CMDC_HEP_TYPE_SYSSTRING,                    /*2 - SYSSTRING */
    CMDC_HEP_TYPE_SYSLOC,                       /*3 - SYSLOC */
    CMDC_HEP_TYPE_SYSLANG,                      /*4 - LANG */
    CMDC_HEP_TYPE_INT,                          /*5 - INT */
    CMDC_HEP_TYPE_INT64,                        /*6 - INT64 */
    CMDC_HEP_TYPE_SYSTIME,                      /*7 - systime */
    CMDC_HEP_TYPE_LAST                          /*8 - LAST */
}HEP_CopyToClientValue;

SYSTEM_STATUS HEP_Response_Get_PropertyCount(CMDC_HEP_API_ObjectHandle_t object_handle, uint32_t propID, uint32_t *numElmts);

SYSTEM_STATUS HEP_Response_Get_PropertyObject(CMDC_HEP_API_ObjectHandle_t object_handle, uint32_t property_id,
                                               uint32_t uiIndex, uint32_t *numElmts, CMDC_HEP_API_ObjectHandle_t *values);

SYSTEM_STATUS HEP_Response_Get_Property(CMDC_HEP_API_ObjectHandle_t object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         void *values,
                                         HEP_CopyToClientValue propType);

#endif

