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
#include "aggregator_util.h"
#include "aggregator_debug.h"

MAG_STATUS Util_CreateDefaultSystemString(uint8_t *str, uint32_t str_len,
                                          SYSTEMSTRING_Handle *handle)
{
    MAG_STATUS status = MAG_STATUS_ERR;
    SYSTEM_STATUS sys_status;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("str = %s str_len =%lu, handle = %p",str,str_len,handle));


    sys_status = SYSTEMSTRING_CreateLong(str, str_len, SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ISO639_any, true, handle);

    if(sys_status == SYSTEMSTRING_STATUS_OK)
    {
        status = MAG_STATUS_OK;
    }

    MAG_FN_EXIT(status);

    return status;
}

uint8_t *Util_Get_String_From_SysString(SYSTEMSTRING_Handle handle)
{
    MAG_ULONG length = 0;
    uint8_t *str = NULL;
    MAG_ULONG actual_len = 0;

    if(handle != SYSTEMSTRING_NULL_HANDLE)
    {
        if(SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UNCHANGED,
                                      (uint32_t *)&length) == SYSTEMSTRING_STATUS_OK)
        {
            str = (uint8_t *)AggregatorMgrAllocMemory(length+1);
            if(str != NULL)
            {
                memset(str, 0, (length+1));

                if(SYSTEMSTRING_GetBytes(handle,
                                      SYSTEMSTRING_ENCODING_UNCHANGED, length,
                                      (uint32_t *)&actual_len, str) != SYSTEMSTRING_STATUS_OK)
                {
                    AggregatorMgrFreeMemory(str);
                    str = NULL;
                }
            }
        }
    }

    return str;
}

