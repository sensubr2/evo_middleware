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
#ifndef __AGGREGATOR_UTIL_H__
#define __AGGREGATOR_UTIL_H__

#include "string.h"
#include "stdint.h"
#include "systemstring.h"
#include "magtype.h"
#include "aggregator_memory_helper.h"

#ifdef __cplusplus
extern "C"{
#endif

MAG_STATUS Util_CreateDefaultSystemString(uint8_t *str, uint32_t str_len,
                                          SYSTEMSTRING_Handle *handle);

uint8_t *Util_Get_String_From_SysString(SYSTEMSTRING_Handle handle);

#ifdef __cplusplus
};
#endif
#endif

