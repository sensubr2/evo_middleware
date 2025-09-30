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

#ifndef _CMDC_HEP_PROPERTY_H
#define _CMDC_HEP_PROPERTY_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include "cmdc_hep_api_common.h"


/**  @brief - 32-bit Create ID - Presently the first 8 bits are reserved for future use. 4 Bits for Module Id, 10 Bits for  Object name and 10 bits for each
of the propert in  Object name */

#define CMDC_HEP_API_CREATE_ID(OBJECTID,PROPERTYID) \
    ((uint32_t)(( ((uint32_t)CMDC_HEP_COMP_ID & (uint32_t)0xF) << 20) | (((uint32_t)(OBJECTID) & (uint32_t)0x3FF) << 10) \
    | ((uint32_t)(PROPERTYID) & (uint32_t)0x3FF) ))

/** @brief - Internal to retrieve */
#define CMDC_HEP_API_GET_MODULE_ID(IDENTIFIER) \
     (((uint32_t)(IDENTIFIER) & 0x00F00000U) >> 20 )

#define CMDC_HEP_API_GET_OBJECT_ID(IDENTIFIER) \
     (((uint32_t)(IDENTIFIER) & 0x000FFD00U) >> 10 )


#define CMDC_HEP_API_GET_PROPERTY_ID(IDENTIFIER) \
    ((uint32_t)(IDENTIFIER) & 0x000003FFU)


#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_HEP_PROPERTY_H */



