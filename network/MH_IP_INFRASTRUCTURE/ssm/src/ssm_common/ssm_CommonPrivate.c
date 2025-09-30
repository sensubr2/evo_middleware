/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This file contains the functionality for string operation.

*************************************************************************/

#include <stdint.h>
#include <string.h>
#include "ssm_debug.h"
#include "ssm_CommonPrivateHeader.h"

/*madhu*/
//#include "ipc_diag.h"


/** @brief Append the source string to destination sting.*/
void SSM_COMMON_StringCat(char * str_dst, const char * str_src, size_t str_dest_max_len)
{
    size_t n = 0U;

    SSM_COMMON_DBG_FN_ENTRY("SSM_COMMON_StringCat");

    /* Check whether there is enough space for the string to be appended. */
    if (strlen(str_src) > ((str_dest_max_len - strlen(str_dst)) - 1U))
    {
        SSM_COMMON_DBG_WARN(("Memory overflow when concatenating %dbytes to buffer with free size %dbytes.", strlen(str_src), (str_dest_max_len - strlen(str_dst) - 1U)));
        n = (str_dest_max_len - strlen(str_dst)) - 1U;
    }
    else
    {
       n = strlen(str_src);
    }

    (void)strncat(str_dst, str_src, n);

    SSM_COMMON_DBG_FN_EXIT(0);
}

/** @brief Copy source string to target string.*/
void SSM_COMMON_StringCopy(char * str_dst,
                           const char * str_src,
                           size_t n)

{
    SSM_COMMON_DBG_FN_ENTRY("SSM_COMMON_StringCopy");

    (void)strncpy(str_dst, str_src, n);

    str_dst[n] = '\0';/* Add a terminator anyway. */

    SSM_COMMON_DBG_FN_EXIT(0);
}


