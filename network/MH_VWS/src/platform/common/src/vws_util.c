/*
 * Copyright (c) Cisco System, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in 
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vws_util.c
 * Description : VWS (server) misc utility functions
 */

#include "system_common.h"
#include "vws.h"
#include "vws_util.h"
#include "string.h"

/***************/
/* Local types */
/***************/

/*******************/
/* Local variables */
/*******************/

/*********************/
/* Local definitions */
/*********************/

/*******************/
/* Local functions */
/*******************/

/**********************/
/* Exported functions */
/**********************/

/** @brief Parse bool value
 *
 *  @param[in] src - source string
 *  @param[out] boolVal - boolean value parsed
 */
SYSTEM_STATUS VWS_Parse_Bool_Value(const char *src, bool *boolVal)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    if (strncmp(src, "true", strlen("true"))==0) *boolVal = true; 
    else if (strncmp(src, "false", strlen("false"))==0) *boolVal = false; 
    else status = VWS_STATUS_FAILED;

    return status;    
}

/** @brief Parse uint32 value
 *
 *  @param[in]  src - source string
 *  @param[out] uint32Val - uint32 value parsed
 */
SYSTEM_STATUS VWS_Parse_UInt32_Value(const char *src, uint32_t *uint32Val)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    if (sscanf(src, "%u", uint32Val) != 1)
    {
       status = VWS_STATUS_FAILED;
    }

    return status;
}

/** @brief Parse string value to enum value according to supplied enum map
 *
 *  @param[in]  str_value  string value
 *  @param[out] int_value  enum value
 *  @param[in]  map        mapping between enum and string
 */
SYSTEM_STATUS VWS_Parse_Enum_String(const char *str_value, uint32_t *int_value, const VWS_Enum_String_Map *map)
{
    for (;map->str_value;map++)
    {
        if (str_value && strncmp(str_value, map->str_value, strlen(map->str_value))==0)
        {
            *int_value = map->int_value;
            return VWS_STATUS_OK;
        }
    }
    *int_value = map->int_value;
    return VWS_STATUS_FAILED;
}

/** @brief Get string value by enum value according to supplied enum map
 *
 *  @param[in] int_value  enum value
 *  @param[in] map        mapping between enum and string
 *
 *  @return string value
 */
const char *VWS_Get_Enum_String(uint32_t int_value, VWS_Enum_String_Map *map)
{
    for (;map->str_value;map++)
    {
        if (int_value == map->int_value)
        {
            return map->str_value;
        }
    }
    return NULL;
}

