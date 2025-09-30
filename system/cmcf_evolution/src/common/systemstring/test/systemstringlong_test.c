/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdlib.h>

#include <Automated.h>

#include <systemconfig.h>
#include "systemstring.h"
#include <memman_api.h>
#include "mem_defs.h"

#define SYSTEMSTRING_DEFAULT_POOL_NAME     "SYSTEMSTRING_NO_CONFIG_FILE"
#define SYSTEMSTRING_DEFAULT_POOL_NAME_LEN strlen(SYSTEMSTRING_DEFAULT_POOL_NAME)
#define MEMORY_POOL_SECTION_NAME           "MEMORY_CONFIGURATION"


typedef struct testLongStringTag testLongString;
struct testLongStringTag
{
    uint16_t length;
    uint8_t encoding;
    uint8_t bytes[65535];
};

testLongString tLongString[] =
{
    {
        258U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
        }
    },

    {
        258U,
        (uint8_t)SYSTEMSTRING_ENCODING_UTF8,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
        }
    },

    {
        352U,
        (uint8_t)SYSTEMSTRING_ENCODING_UTF16,
        {
            0xffU, 0xfeU, 0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U,
            0x20U, 0x00U, 0x71U, 0x00U, 0x75U, 0x00U, 0x69U, 0x00U,
            0x63U, 0x00U, 0x6bU, 0x00U, 0x20U, 0x00U, 0x62U, 0x00U,
            0x72U, 0x00U, 0x6fU, 0x00U, 0x77U, 0x00U, 0x6eU, 0x00U,
            0x20U, 0x00U, 0x66U, 0x00U, 0x6fU, 0x00U, 0x78U, 0x00U,
            0x20U, 0x00U, 0x6aU, 0x00U, 0x75U, 0x00U, 0x6dU, 0x00U,
            0x70U, 0x00U, 0x73U, 0x00U, 0x20U, 0x00U, 0x6fU, 0x00U,
            0x76U, 0x00U, 0x65U, 0x00U, 0x72U, 0x00U, 0x20U, 0x00U,
            0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U, 0x20U, 0x00U,
            0x6cU, 0x00U, 0x61U, 0x00U, 0x7aU, 0x00U, 0x79U, 0x00U,
            0x20U, 0x00U, 0x64U, 0x00U, 0x6fU, 0x00U, 0x67U, 0x00U,
            0xffU, 0xfeU, 0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U,
            0x20U, 0x00U, 0x71U, 0x00U, 0x75U, 0x00U, 0x69U, 0x00U,
            0x63U, 0x00U, 0x6bU, 0x00U, 0x20U, 0x00U, 0x62U, 0x00U,
            0x72U, 0x00U, 0x6fU, 0x00U, 0x77U, 0x00U, 0x6eU, 0x00U,
            0x20U, 0x00U, 0x66U, 0x00U, 0x6fU, 0x00U, 0x78U, 0x00U,
            0x20U, 0x00U, 0x6aU, 0x00U, 0x75U, 0x00U, 0x6dU, 0x00U,
            0x70U, 0x00U, 0x73U, 0x00U, 0x20U, 0x00U, 0x6fU, 0x00U,
            0x76U, 0x00U, 0x65U, 0x00U, 0x72U, 0x00U, 0x20U, 0x00U,
            0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U, 0x20U, 0x00U,
            0x6cU, 0x00U, 0x61U, 0x00U, 0x7aU, 0x00U, 0x79U, 0x00U,
            0x20U, 0x00U, 0x64U, 0x00U, 0x6fU, 0x00U, 0x67U, 0x00U,
            0xffU, 0xfeU, 0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U,
            0x20U, 0x00U, 0x71U, 0x00U, 0x75U, 0x00U, 0x69U, 0x00U,
            0x63U, 0x00U, 0x6bU, 0x00U, 0x20U, 0x00U, 0x62U, 0x00U,
            0x72U, 0x00U, 0x6fU, 0x00U, 0x77U, 0x00U, 0x6eU, 0x00U,
            0x20U, 0x00U, 0x66U, 0x00U, 0x6fU, 0x00U, 0x78U, 0x00U,
            0x20U, 0x00U, 0x6aU, 0x00U, 0x75U, 0x00U, 0x6dU, 0x00U,
            0x70U, 0x00U, 0x73U, 0x00U, 0x20U, 0x00U, 0x6fU, 0x00U,
            0x76U, 0x00U, 0x65U, 0x00U, 0x72U, 0x00U, 0x20U, 0x00U,
            0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U, 0x20U, 0x00U,
            0x6cU, 0x00U, 0x61U, 0x00U, 0x7aU, 0x00U, 0x79U, 0x00U,
            0x20U, 0x00U, 0x64U, 0x00U, 0x6fU, 0x00U, 0x67U, 0x00U,
            0xffU, 0xfeU, 0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U,
            0x20U, 0x00U, 0x71U, 0x00U, 0x75U, 0x00U, 0x69U, 0x00U,
            0x63U, 0x00U, 0x6bU, 0x00U, 0x20U, 0x00U, 0x62U, 0x00U,
            0x72U, 0x00U, 0x6fU, 0x00U, 0x77U, 0x00U, 0x6eU, 0x00U,
            0x20U, 0x00U, 0x66U, 0x00U, 0x6fU, 0x00U, 0x78U, 0x00U,
            0x20U, 0x00U, 0x6aU, 0x00U, 0x75U, 0x00U, 0x6dU, 0x00U,
            0x70U, 0x00U, 0x73U, 0x00U, 0x20U, 0x00U, 0x6fU, 0x00U,
            0x76U, 0x00U, 0x65U, 0x00U, 0x72U, 0x00U, 0x20U, 0x00U,
            0x74U, 0x00U, 0x68U, 0x00U, 0x65U, 0x00U, 0x20U, 0x00U,
            0x6cU, 0x00U, 0x61U, 0x00U, 0x7aU, 0x00U, 0x79U, 0x00U,
            0x20U, 0x00U, 0x64U, 0x00U, 0x6fU, 0x00U, 0x67U, 0x00U,
        }
    },

    {
        332U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x11U, 0x00U, 0x56U, 0x00U, 0x61U, 0x00U, 0x74U, 0x00U,
            0x65U, 0x00U, 0x6cU, 0x00U, 0x2eU, 0x00U, 0x20U, 0x04U,
            0x18U, 0x04U, 0x41U, 0x04U, 0x42U, 0x04U, 0x3eU, 0x04U,
            0x40U, 0x04U, 0x38U, 0x04U, 0x47U, 0x04U, 0x35U, 0x04U,
            0x41U, 0x04U, 0x3aU, 0x04U, 0x30U, 0x04U, 0x4fU, 0x00U,
            0x20U, 0x04U, 0x34U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U,
            0x3cU, 0x04U, 0x30U, 0x00U, 0x2cU, 0x00U, 0x20U, 0x04U,
            0x24U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U, 0x3dU, 0x04U,
            0x46U, 0x04U, 0x38U, 0x04U, 0x4fU, 0x00U, 0x2cU, 0x00U,
            0x20U, 0x00U, 0x32U, 0x00U, 0x30U, 0x00U, 0x30U, 0x00U,
            0x30U, 0x00U, 0x2eU,
            0x11U, 0x00U, 0x56U, 0x00U, 0x61U, 0x00U, 0x74U, 0x00U,
            0x65U, 0x00U, 0x6cU, 0x00U, 0x2eU, 0x00U, 0x20U, 0x04U,
            0x18U, 0x04U, 0x41U, 0x04U, 0x42U, 0x04U, 0x3eU, 0x04U,
            0x40U, 0x04U, 0x38U, 0x04U, 0x47U, 0x04U, 0x35U, 0x04U,
            0x41U, 0x04U, 0x3aU, 0x04U, 0x30U, 0x04U, 0x4fU, 0x00U,
            0x20U, 0x04U, 0x34U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U,
            0x3cU, 0x04U, 0x30U, 0x00U, 0x2cU, 0x00U, 0x20U, 0x04U,
            0x24U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U, 0x3dU, 0x04U,
            0x46U, 0x04U, 0x38U, 0x04U, 0x4fU, 0x00U, 0x2cU, 0x00U,
            0x20U, 0x00U, 0x32U, 0x00U, 0x30U, 0x00U, 0x30U, 0x00U,
            0x30U, 0x00U, 0x2eU,
            0x11U, 0x00U, 0x56U, 0x00U, 0x61U, 0x00U, 0x74U, 0x00U,
            0x65U, 0x00U, 0x6cU, 0x00U, 0x2eU, 0x00U, 0x20U, 0x04U,
            0x18U, 0x04U, 0x41U, 0x04U, 0x42U, 0x04U, 0x3eU, 0x04U,
            0x40U, 0x04U, 0x38U, 0x04U, 0x47U, 0x04U, 0x35U, 0x04U,
            0x41U, 0x04U, 0x3aU, 0x04U, 0x30U, 0x04U, 0x4fU, 0x00U,
            0x20U, 0x04U, 0x34U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U,
            0x3cU, 0x04U, 0x30U, 0x00U, 0x2cU, 0x00U, 0x20U, 0x04U,
            0x24U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U, 0x3dU, 0x04U,
            0x46U, 0x04U, 0x38U, 0x04U, 0x4fU, 0x00U, 0x2cU, 0x00U,
            0x20U, 0x00U, 0x32U, 0x00U, 0x30U, 0x00U, 0x30U, 0x00U,
            0x30U, 0x00U, 0x2eU,
            0x11U, 0x00U, 0x56U, 0x00U, 0x61U, 0x00U, 0x74U, 0x00U,
            0x65U, 0x00U, 0x6cU, 0x00U, 0x2eU, 0x00U, 0x20U, 0x04U,
            0x18U, 0x04U, 0x41U, 0x04U, 0x42U, 0x04U, 0x3eU, 0x04U,
            0x40U, 0x04U, 0x38U, 0x04U, 0x47U, 0x04U, 0x35U, 0x04U,
            0x41U, 0x04U, 0x3aU, 0x04U, 0x30U, 0x04U, 0x4fU, 0x00U,
            0x20U, 0x04U, 0x34U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U,
            0x3cU, 0x04U, 0x30U, 0x00U, 0x2cU, 0x00U, 0x20U, 0x04U,
            0x24U, 0x04U, 0x40U, 0x04U, 0x30U, 0x04U, 0x3dU, 0x04U,
            0x46U, 0x04U, 0x38U, 0x04U, 0x4fU, 0x00U, 0x2cU, 0x00U,
            0x20U, 0x00U, 0x32U, 0x00U, 0x30U, 0x00U, 0x30U, 0x00U,
            0x30U, 0x00U, 0x2eU,
        }
    },

    {
        9U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x20U,0x42U, 0x42U, 0x43U, 0x20U, 0x46U, 0x4fU, 0x55U, 0x52U,
        }
    },

    {
        0U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
        ""
    },

    {
        258U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
        }
    },

	{
        256U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U,
        }
    },

};


const int32_t tLongStringSize = (int32_t)(sizeof(tLongString) / sizeof (testLongString));

SYSTEMSTRING_Handle tHandle[sizeof(tLongString) / sizeof (testLongString)];
SYSTEMSTRING_Handle tClone[sizeof(tLongString) / sizeof (testLongString)];
SYSTEMLANG_ISO639 tLanguage[sizeof(tLongString) / sizeof (testLongString)];


void testLongCreateWrongParam(void);
void testLongCreate(void);
void testLongClone(void);
void testLongCloneNonClonable(void);
void testLongGetBytes(void);
void testLongSerialize(void);
void testLongEquals(void);
void CheckLongMemory(void);
extern int32_t initSystemstringSuite(void);
extern int32_t termSystemstringSuite(void);
/* Added for porting from fusion to evolution */
extern MEMMAN_API_MemoryPoolHandle *gSysStringTestPool;

CU_ErrorCode addSystemstringLongTests(CU_pSuite pSuite);

#define MEMMAN_API_AllocStatic(SIZE)\
            (uint8_t*)MEMMAN_API_AllocStaticP(gSysStringTestPool, SIZE)

#define MEMMAN_API_FreeStatic(SIZE)\
            MEMMAN_API_FreeStaticP(gSysStringTestPool, SIZE)


/**
 * @brief testLongCreateWrongParam
  *
  *
  *  @if REQPRO
  *  \li \b TEST 2.1
  *  \li \b REQUIREMENTS 193326
  *  @endif
  *
 */
void testLongCreateWrongParam(void)
{
    SYSTEM_STATUS error;

    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)-1, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length,(SYSTEMSTRING_Encoding)-1, tLanguage[0], true, NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);
}

/**
 * @brief testLongCreate
  *
  *
  *  @if REQPRO
  *  \li \b TEST 2.2
  *  \li \b REQUIREMENTS 193322 193323 193324 193325 193326 193327 193331 193332 193333 193334 193335
  *  @endif
  *
 */
void testLongCreate(void)
{
    SYSTEM_STATUS error;
    uint32_t result;
    SYSTEMLANG_ISO639 language;
    bool equal;

    /* Create object */
    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check object properties */
    error = SYSTEMSTRING_GetByteLength(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].length);

    error = SYSTEMSTRING_GetCharacterLength(tHandle[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].length);

    error = SYSTEMSTRING_GetEncoding(tHandle[0], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].encoding);

    error = SYSTEMSTRING_GetLanguage(tHandle[0], &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[0], &equal);
	CU_ASSERT_EQUAL(error, SYSTEMLANG_STATUS_OK);
    CU_ASSERT(equal);

    error = SYSTEMSTRING_IsClonable(tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT(equal);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /*******************************/
    /* Case of a zero-sized object */
    /*******************************/

    /* Create object */
    error = SYSTEMSTRING_Create(tLongString[5].bytes, (uint8_t)tLongString[5].length, (SYSTEMSTRING_Encoding)tLongString[5].encoding, tLanguage[5], true, &tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check object properties */
    error = SYSTEMSTRING_GetByteLength(tHandle[5], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].length);

    error = SYSTEMSTRING_GetCharacterLength(tHandle[5], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].length);

    error = SYSTEMSTRING_GetEncoding(tHandle[5], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].encoding);

    error = SYSTEMSTRING_GetLanguage(tHandle[5], &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[5], &equal);
	CU_ASSERT_EQUAL(error, SYSTEMLANG_STATUS_OK);
    CU_ASSERT(equal);

    error = SYSTEMSTRING_IsClonable(tHandle[5], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT(equal);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

}

/**
 * @brief testLongClone
  *
  *
  *  @if REQPRO
  *  \li \b TEST 2.1
  *  \li \b REQUIREMENTS 193324 193325 193328 193330 193331 193332 193333 193334 193335
  *  @endif
  *
 */
void testLongClone(void)
{
    SYSTEM_STATUS error;
    uint32_t result;
    SYSTEMLANG_ISO639 language;
    bool equal;

    /* Create object */
    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Clone a NULL handle */
    error = SYSTEMSTRING_Clone(NULL, &tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_Clone(tHandle[0], NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /* Clone a clonable object */
    error = SYSTEMSTRING_Clone(tHandle[0], &tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check that clone has the same properties as source object */
    error = SYSTEMSTRING_GetByteLength(tClone[0], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].length);

    error = SYSTEMSTRING_GetCharacterLength(tClone[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].length);

    error = SYSTEMSTRING_GetEncoding(tClone[0], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].encoding);

    error = SYSTEMSTRING_GetLanguage(tClone[0], &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[0], &equal);
	CU_ASSERT_EQUAL(error, SYSTEMLANG_STATUS_OK);
    CU_ASSERT(equal);

    error = SYSTEMSTRING_IsClonable(tClone[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT(equal);

    /* Destroy both clone and source object */
    error = SYSTEMSTRING_Destroy(tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /*******************************/
    /* Case of a zero-sized object */
    /*******************************/

    /* Create object */
    error = SYSTEMSTRING_Create(tLongString[5].bytes,  (uint8_t)tLongString[5].length, (SYSTEMSTRING_Encoding)tLongString[5].encoding, tLanguage[5], true, &tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Clone a clonable object */
    error = SYSTEMSTRING_Clone(tHandle[5], &tClone[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check that clone has the same properties as source object */
    error = SYSTEMSTRING_GetByteLength(tClone[5], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].length);

    error = SYSTEMSTRING_GetCharacterLength(tClone[5], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].length);

    error = SYSTEMSTRING_GetEncoding(tClone[5], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].encoding);

    error = SYSTEMSTRING_GetLanguage(tClone[5], &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[5], &equal);
	CU_ASSERT_EQUAL(error, SYSTEMLANG_STATUS_OK);
    CU_ASSERT(equal);

    error = SYSTEMSTRING_IsClonable(tClone[5], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT(equal);

    /* Destroy both clone and source object */
    error = SYSTEMSTRING_Destroy(tClone[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
}

/**
 * @brief testLongCloneNonClonable
  *
  *
  *  @if REQPRO
  *  \li \b TEST 2.2
  *  \li \b REQUIREMENTS 193329 193330
  *  @endif
  *
 */
void testLongCloneNonClonable(void)
{
    SYSTEM_STATUS error;
    bool clonable = true;

    /* Create non-clonable object */
    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[0], false, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_IsClonable(tHandle[0], &clonable);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(clonable,false);

    error = SYSTEMSTRING_Clone(tHandle[0], &tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NOT_CLONABLE);

    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
}

/**
 * @brief testLongGetBytes
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.1
  *  \li \b REQUIREMENTS 193335 151530
  *  @endif
  *
 */
void testLongGetBytes(void)
{
    SYSTEM_STATUS error;
    uint32_t byteLength;
    uint32_t actualLength;
    uint8_t *bufferTooSmall, *bufferOk;

    /* Create object */
    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(NULL, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetByteLength(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tLongString[0].length);

    bufferTooSmall = MEMMAN_API_AllocStatic(byteLength / 2U);
    CU_ASSERT_PTR_NOT_NULL(bufferTooSmall);

    error = SYSTEMSTRING_GetBytes(NULL, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength / 2U, &actualLength, bufferTooSmall);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetBytes(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength / 2U, &actualLength, bufferTooSmall);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength / 2U);
    CU_ASSERT_EQUAL(memcmp(bufferTooSmall, tLongString[0].bytes, (size_t)actualLength), 0);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk, tLongString[0].bytes, (size_t)actualLength), 0);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* DVB / ISO-8859-1 */

    error = SYSTEMSTRING_CreateLong(tLongString[4].bytes, tLongString[4].length, (SYSTEMSTRING_Encoding)tLongString[4].encoding, tLanguage[4], true, &tHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[4], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetBytes(tHandle[4], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tLongString[4].length);

    error = SYSTEMSTRING_GetBytes(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp((const uint8_t*)bufferOk, (const uint8_t*)tLongString[4].bytes, (size_t)actualLength), 0);

    error = SYSTEMSTRING_GetByteLength(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tLongString[4].length);

    error = SYSTEMSTRING_GetBytes(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp((const uint8_t*)bufferOk, (const uint8_t*)tLongString[4].bytes, (size_t)actualLength), 0);

    /* Error cases */
    error = SYSTEMSTRING_CreateLong(tLongString[3].bytes, tLongString[3].length, (SYSTEMSTRING_Encoding)tLongString[3].encoding, tLanguage[3], true, &tHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetBytes(tHandle[3], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetBytes(tHandle[3], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = MEMMAN_API_FreeStatic(bufferTooSmall);
    error = MEMMAN_API_FreeStatic(bufferOk);

    /* Destroy objects */
    error = SYSTEMSTRING_Destroy(tHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(tHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Case of a zero-sized object */
    /* Create object */
    error = SYSTEMSTRING_CreateLong(tLongString[5].bytes, tLongString[5].length, (SYSTEMSTRING_Encoding)tLongString[5].encoding, tLanguage[5], true, &tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[5], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tLongString[5].length);

    error = SYSTEMSTRING_GetBytes(tHandle[5], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk, tLongString[5].bytes, (size_t)actualLength), 0);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Size in multiple of 256 bytes */

    error = SYSTEMSTRING_CreateLong(tLongString[7].bytes, tLongString[7].length, (SYSTEMSTRING_Encoding)tLongString[7].encoding, tLanguage[7], true, &tHandle[7]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[7], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tLongString[7].length);

    error = SYSTEMSTRING_GetBytes(tHandle[7], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp((const uint8_t*)bufferOk, (const uint8_t*)tLongString[7].bytes, (size_t)actualLength), 0);

    /* Destroy objects */
    error = SYSTEMSTRING_Destroy(tHandle[7]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
}

/**
 * @brief testLongSerialize
  *
  *
  *  @if REQPRO
  *  \li \b TEST 4.1
  *  \li \b REQUIREMENTS 193324 193325 193331 193332 193333 193334 193335 202086 202087 202088
  *  @endif
  *
 */
void testLongSerialize(void)
{

/*lint --e{960}*/#define BUFLEN 300U

    SYSTEM_STATUS error;
    uint32_t result;
    SYSTEMLANG_ISO639 language;
    bool equal;
    uint8_t buffer[BUFLEN];
    uint32_t buffer_length1 = BUFLEN;
    uint32_t buffer_length2 = BUFLEN;
    uint32_t sSize;
    SYSTEMSTRING_Handle handle;

    /* Create object */
    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetSerializedSize(NULL, &sSize);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_Serialize(NULL, buffer, &buffer_length1);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetSerializedSize(tHandle[0], &sSize);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Serialize(tHandle[0], buffer, &buffer_length1);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(buffer_length1, sSize);

    buffer_length2 = buffer_length1;
    error = SYSTEMSTRING_DeSerialize(NULL, buffer, &buffer_length2);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);
    error = SYSTEMSTRING_DeSerialize(&handle, buffer, &buffer_length2);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(buffer_length2, buffer_length1);

    /* Check object properties */
    error = SYSTEMSTRING_GetByteLength(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].length);

    error = SYSTEMSTRING_GetCharacterLength(handle, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].length);

    error = SYSTEMSTRING_GetEncoding(handle, (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[0].encoding);

    error = SYSTEMSTRING_GetLanguage(handle, &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[0], &equal);
	CU_ASSERT_EQUAL(error, SYSTEMLANG_STATUS_OK);
    CU_ASSERT(equal);

    error = SYSTEMSTRING_IsClonable(handle, &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT(equal);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(handle);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /*******************************/
    /* Case of a zero-sized object */
    /*******************************/
    /* Create object */
    error = SYSTEMSTRING_CreateLong(tLongString[5].bytes, tLongString[5].length, (SYSTEMSTRING_Encoding)tLongString[5].encoding, tLanguage[5], true, &tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetSerializedSize(tHandle[5], &sSize);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Serialize(tHandle[5], buffer, &buffer_length1);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(buffer_length1, sSize);

    buffer_length2 = buffer_length1;
    error = SYSTEMSTRING_DeSerialize(&handle, buffer, &buffer_length2);
    CU_ASSERT_EQUAL_FATAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(buffer_length2, buffer_length1);

    /* Check object properties */
    error = SYSTEMSTRING_GetByteLength(tHandle[5], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].length);

    error = SYSTEMSTRING_GetCharacterLength(handle, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].length);

    error = SYSTEMSTRING_GetEncoding(handle, (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tLongString[5].encoding);

    error = SYSTEMSTRING_GetLanguage(handle, &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[5], &equal);
	CU_ASSERT_EQUAL(error, SYSTEMLANG_STATUS_OK);
    CU_ASSERT(equal);

    error = SYSTEMSTRING_IsClonable(handle, &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT(equal);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(handle);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


}

/**
 * @brief testLongEquals
  *
  *
  *  @if REQPRO
  *  \li \b TEST 5.1
  *  \li \b REQUIREMENTS 202089
  *  @endif
  *
 */
void testLongEquals(void)
{
    SYSTEM_STATUS error;
    bool equal;
    SYSTEMSTRING_Handle otherHandle[7];

    error = SYSTEMSTRING_Equals(NULL, NULL, &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /* Create object */
    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Clone a clonable object */
    error = SYSTEMSTRING_Clone(tHandle[0], &tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Compare that clone with source object */
    error = SYSTEMSTRING_Equals(tClone[0], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, true);

    /* Create other objects */
    error = SYSTEMSTRING_CreateLong(tLongString[2].bytes, tLongString[2].length, (SYSTEMSTRING_Encoding)tLongString[2].encoding, tLanguage[2], true, &otherHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, SYSTEMSTRING_ENCODING_ISO_8859_1, tLanguage[0], true, &otherHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[0], false, &otherHandle[2]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_CreateLong(tLongString[0].bytes, tLongString[0].length, (SYSTEMSTRING_Encoding)tLongString[0].encoding, tLanguage[1], true, &otherHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_CreateLong(tLongString[6].bytes, tLongString[0].length,(SYSTEMSTRING_Encoding) tLongString[0].encoding, tLanguage[0], true, &otherHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_CreateLong(tLongString[4].bytes, tLongString[4].length, (SYSTEMSTRING_Encoding)tLongString[4].encoding, tLanguage[4], true, &otherHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tLongString[4].bytes, (uint8_t)tLongString[4].length, (SYSTEMSTRING_Encoding)tLongString[4].encoding, tLanguage[4], true, &otherHandle[6]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Compare with objects that are different */
    error = SYSTEMSTRING_Equals(otherHandle[5], otherHandle[6], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, true);

    error = SYSTEMSTRING_Equals(otherHandle[0], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, false);

    error = SYSTEMSTRING_Equals(otherHandle[1], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, true);

    error = SYSTEMSTRING_Equals(otherHandle[2], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, false);

    error = SYSTEMSTRING_Equals(otherHandle[3], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, false);

    error = SYSTEMSTRING_Equals(otherHandle[4], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, false);

    /* Destroy objects */
    error = SYSTEMSTRING_Destroy(tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(otherHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(otherHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(otherHandle[2]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(otherHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Destroy(otherHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

}



CU_ErrorCode addSystemstringLongTests(CU_pSuite pSuite)
{
    CU_pTest pT_Run;

    pT_Run = CU_add_test(pSuite, "1.1 Create Long object, wrong parameters", testLongCreateWrongParam);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "1.2 Create Long object", testLongCreate);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "2.1 Clone Long object", testLongClone);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "2.2 Clone non clonable Long object", testLongCloneNonClonable);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "3.1 Long GetBytes", testLongGetBytes);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "4.1 Long Serialize", testLongSerialize);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "5.1 Long Equals", testLongEquals);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    return CU_get_error();
}

