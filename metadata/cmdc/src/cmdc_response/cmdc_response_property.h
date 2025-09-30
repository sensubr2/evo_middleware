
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

#ifndef _CMDC_RESPONSE_PROPERTY_H
#define _CMDC_RESPONSE_PROPERTY_H

typedef enum _cmdc_CopyToClientValue
{
    CMDC_TYPE_NOT_DEFINED,                  /*0 - UNDEFINED */
    CMDC_TYPE_BOOL,                         /*1 - BOOL */
    CMDC_TYPE_SYSSTRING,                    /*2 - SYSSTRING */
    CMDC_TYPE_SYSLOC,                       /*3 - SYSLOC */
    CMDC_TYPE_SYSLANG,                      /*4 - LANG */
    CMDC_TYPE_INT,                          /*5 - INT */
    CMDC_TYPE_INT64,                        /*6 - INT64 */
    CMDC_TYPE_SYSTIME,                      /*7 - systime */
    CMDC_TYPE_LAST                          /*8 - LAST */
}Cmdc_CopyToClientValue;

SYSTEM_STATUS Cmdc_Response_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t *numElmts);

SYSTEM_STATUS Cmdc_Response_Get_PropertyObject(CMDC_API_Object_Handle object_handle, uint32_t property_id,
                                               uint32_t uiIndex, uint32_t *numElmts, CMDC_API_Object_Handle *values);

SYSTEM_STATUS CMDC_Response_Get_Dynamic_SYSLOC_KV_Pairs(CMDC_API_Object_Handle parentObjHandle,
                                                        uint32_t dynamicKeyPropId,
                                                        uint32_t dynamicValuePropId,
                                                        uint32_t *numOfDynamicKVPair,
                                                        uint32_t indx,
                                                        SYSTEMLOCATOR_Handle *keyList,
                                                        CMDC_API_Object_Handle *valList );


SYSTEM_STATUS Cmdc_Response_Get_DynamicPropertyObjects(CMDC_API_Object_Handle parentObjectHandle,
                                                       uint32_t dynamicValuePropId,
                                                       uint32_t uiIndx,
                                                       uint32_t *numElmts,
                                                       CMDC_API_Object_Handle *values);

SYSTEM_STATUS Cmdc_Response_Get_Property(CMDC_API_Object_Handle object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         void *values,
                                         Cmdc_CopyToClientValue propType);

#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED
#ifndef EVOLUTION_DONT_USE_GENERIC_ID_LOCATOR
#define CMDC_DVB_EVENT_ID_HACK  /* Hack for Event ID on Evolution. Remove later */
#endif
#endif

#ifdef CMDC_DVB_EVENT_ID_HACK
#define CMDC_MAX_SYSLOC_STRING_SIZE         128U
uint16_t HackCmdc_GetEventIDForLTV(CMDC_Response_Data_t *pObjData);
#endif

#endif
