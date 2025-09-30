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
 */

#include<stdint.h>

#include "ma_db_diag.h"
#include "ma_db_api.h"
#include "ma_db_internal.h"
#include "ma_db_cmcf_util.h"

MA_DB_STATUS Ma_Db_Util_Create_Def_SysString(uint8_t *str, uint32_t str_len,
                                             MA_DB_SYSTEM_STRING *handle)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    SYSTEM_STATUS sys_status;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_PARAMS(("Str = %s, str_len = %lu, handle = %p",str,str_len,handle));

    if((sys_status = SYSTEMSTRING_CreateLong(str, str_len, SYSTEMSTRING_ENCODING_UTF8,
                                             SYSTEMLANG_ISO639_any, true, handle))
                                             != SYSTEMSTRING_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("SYSTEMSTRING_CreateLong failed status = 0x%x!!!",sys_status));
        status = MA_DB_STATUS_FAILED;
    }

    MA_DB_FN_EXIT(status);


    return status;
}

uint8_t *Ma_Db_Get_String_From_SysString(MA_DB_SYSTEM_STRING handle)
{
    MA_DB_ULONG length = 0;
    uint8_t *str = NULL;
    MA_DB_ULONG actual_len = 0;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_PARAMS(("Handle = %p",handle));

    if(handle != SYSTEMSTRING_NULL_HANDLE)
    {
        if(SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UNCHANGED,
                                   (uint32_t *)&length) == SYSTEMSTRING_STATUS_OK)
        {
            str = (uint8_t *)MA_DB_MALLOC(length+1);
            if(str != NULL)
            {
                memset(str, 0, (length+1));

                if(SYSTEMSTRING_GetBytes(handle,
                                      SYSTEMSTRING_ENCODING_UNCHANGED, length,
                                      (uint32_t *)&actual_len, str) != SYSTEMSTRING_STATUS_OK)
                {
                    MA_DB_FREE(str);
                    str = NULL;
                }
            }
        }
    }

    return str;
}


