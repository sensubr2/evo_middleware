/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */
#ifndef VWS_UTIL_H
#define VWS_UTIL_H

#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "string.h"

EXTERN_C_BEGIN

/** @addtogroup VWS_API
 * @{
 */

#define VWS_STRING_MATCH_PREFIX(str, prefix) (strncmp(str, prefix, strlen(prefix))==0)

typedef struct VWS_Enum_String_Map
{
    uint32_t int_value;
    const char *str_value;
} VWS_Enum_String_Map;


/** @brief Parse bool value
 *
 *  @param[in] src - source string
 *  @param[out] boolVal - boolean value parsed
 */
SYSTEM_STATUS VWS_Parse_Bool_Value(const char *src, bool *boolVal);

/** @brief Parse uint32 value
 *
 *  @param[in]  src - source string
 *  @param[out] uint32Val - uint32 value parsed
 */
SYSTEM_STATUS VWS_Parse_UInt32_Value(const char *src, uint32_t *uint32Val);

/** @brief Parse string value to enum value according to supplied enum map
 *
 *  @param[in]  str_value  string value
 *  @param[out] int_value  enum value
 *  @param[in]  map        mapping between enum and string
 */
SYSTEM_STATUS VWS_Parse_Enum_String(const char *src_value, uint32_t *int_value, const VWS_Enum_String_Map *map);

/** @brief Get string value by enum value according to supplied enum map
 *
 *  @param[in] int_value  enum value
 *  @param[in] map        mapping between enum and string
 *
 *  @return string value
 */
const char *VWS_Get_Enum_String(uint32_t int_value, VWS_Enum_String_Map *map);

EXTERN_C_END

#endif /* VWS_UTIL_H */
