/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        ma_db_cmcf_util.h
 */

#ifndef MA_DB_CMCF_UTIL_H
#define MA_DB_CMCF_UTIL_H

#include <stdint.h>
#include "ma_db_type.h"
#include "systemstring.h"

MA_DB_STATUS Ma_Db_Util_Create_Def_SysString(uint8_t *str, uint32_t str_len,
                                             MA_DB_SYSTEM_STRING *handle);

uint8_t *Ma_Db_Get_String_From_SysString(MA_DB_SYSTEM_STRING handle);

#endif

