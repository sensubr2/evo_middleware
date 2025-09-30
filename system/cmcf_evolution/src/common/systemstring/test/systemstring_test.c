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

#ifdef USE_PLUGFS
#include <nds/xstd.h>
#include <nds/xstore.h>
#endif /* USE_PLUGFS */

#ifdef CUNIT_USE_BASIC
#include <Basic.h>
#else /* CUNIT_USE_BASIC */
#include <Automated.h>
#endif /* CUNIT_USE_BASIC */

#include <systemconfig.h>
#include "systemstring.h"
#include "memman_api.h"
#include <systemutil_common.h>
#include <systemutil_thread.h>

#define SYSTEM_STRING_TEST_PRINT(_X__) /*printf _X__*/

extern CU_ErrorCode addSystemstringLongTests(CU_pSuite pSuite);

#define SYSTEMSTRING_DEFAULT_POOL_NAME     "SYSTEMSTRING_NO_CONFIG_FILE"
#define SYSTEMSTRING_DEFAULT_POOL_NAME_LEN strlen(SYSTEMSTRING_DEFAULT_POOL_NAME)
#define MEMORY_POOL_SECTION_NAME           "MEMORY_CONFIGURATION"

/* Added for porting from fusion to evolution */
MEMMAN_API_MemoryPoolHandle *gSysStringTestPool;
#define MEMMAN_API_MemoryInit(_a, _b, _c, _d)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(&gSysStringTestPool,"SYSTEM STRING tests", _a, _b)

#define MEMMAN_API_AllocStatic(SIZE)\
            (uint8_t*)MEMMAN_API_AllocStaticP(gSysStringTestPool, SIZE)

#define MEMMAN_API_FreeStatic(SIZE)\
            MEMMAN_API_FreeStaticP(gSysStringTestPool, SIZE)

#define SYSTEMUTIL_THR_Init()\
            ((SYSTEM_STATUS) SYSTEMUTIL_STATUS_OK)

#define SYSTEMUTIL_THR_SetProcessName(a, b)\
            ((SYSTEM_STATUS) SYSTEMUTIL_STATUS_OK)

#define SYSTEMUTIL_THR_Term()\
            ((SYSTEM_STATUS) SYSTEMUTIL_STATUS_OK)

int32_t systemstring_test_main(void);

extern bool g_support_shekel_mapping;
typedef struct testStringTag testString;
struct testStringTag
{
    uint8_t length;
    uint8_t encoding;
    uint8_t bytes[255];
};

uint8_t service_name[25] =  {
                                0x05U,0x86U,(uint8_t)'P',0x87U,(uint8_t)'a',(uint8_t)'y',(uint8_t)' ',0x86U,(uint8_t)'M',0x87U,(uint8_t)'o',(uint8_t)'v',(uint8_t)'i',(uint8_t)'e',(uint8_t)' ',
                                0x86U,(uint8_t)'C',0x87U,(uint8_t)'h',(uint8_t)'a',(uint8_t)'n',(uint8_t)'n',(uint8_t)'e',(uint8_t)'i',0U
                            };

/* 8859-5,8859-6,8859-7,8859-8,8859-9,8859-10,8859-14 -> to UTF8 conversion LookUp table */
uint8_t utf8_8859_5[290] =
                            {
								0x20U,	0x21U,	0x22U,	0x23U,	0xe2U,	0x82U,	0xaaU,	0x25U,	0x26U,	0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,

                                0xa0U,  0xd0U,  0x81U,  0xd0U,  0x82U,  0xd0U,  0x83U,  0xd0U,
                                0x84U,  0xd0U,  0x85U,  0xd0U,  0x86U,  0xd0U,  0x87U,  0xd0U,
                                0x88U,  0xd0U,  0x89U,  0xd0U,  0x8aU,  0xd0U,  0x8bU,  0xd0U,
                                0x8cU,  0xc2U,  0xadU,  0xd0U,  0x8eU,  0xd0U,  0x8fU,  0xd0U,
                                0x90U,  0xd0U,  0x91U,  0xd0U,  0x92U,  0xd0U,  0x93U,  0xd0U,
                                0x94U,  0xd0U,  0x95U,  0xd0U,  0x96U,  0xd0U,  0x97U,  0xd0U,
                                0x98U,  0xd0U,  0x99U,  0xd0U,  0x9aU,  0xd0U,  0x9bU,  0xd0U,
                                0x9cU,  0xd0U,  0x9dU,  0xd0U,  0x9eU,  0xd0U,  0x9fU,  0xd0U,
                                0xa0U,  0xd0U,  0xa1U,  0xd0U,  0xa2U,  0xd0U,  0xa3U,  0xd0U,
                                0xa4U,  0xd0U,  0xa5U,  0xd0U,  0xa6U,  0xd0U,  0xa7U,  0xd0U,
                                0xa8U,  0xd0U,  0xa9U,  0xd0U,  0xaaU,  0xd0U,  0xabU,  0xd0U,
                                0xacU,  0xd0U,  0xadU,  0xd0U,  0xaeU,  0xd0U,  0xafU,  0xd0U,
                                0xb0U,  0xd0U,  0xb1U,  0xd0U,  0xb2U,  0xd0U,  0xb3U,  0xd0U,
                                0xb4U,  0xd0U,  0xb5U,  0xd0U,  0xb6U,  0xd0U,  0xb7U,  0xd0U,
                                0xb8U,  0xd0U,  0xb9U,  0xd0U,  0xbaU,  0xd0U,  0xbbU,  0xd0U,
                                0xbcU,  0xd0U,  0xbdU,  0xd0U,  0xbeU,  0xd0U,  0xbfU,  0xd1U,
                                0x80U,  0xd1U,  0x81U,  0xd1U,  0x82U,  0xd1U,  0x83U,  0xd1U,
                                0x84U,  0xd1U,  0x85U,  0xd1U,  0x86U,  0xd1U,  0x87U,  0xd1U,
                                0x88U,  0xd1U,  0x89U,  0xd1U,  0x8aU,  0xd1U,  0x8bU,  0xd1U,
                                0x8cU,  0xd1U,  0x8dU,  0xd1U,  0x8eU,  0xd1U,  0x8fU,  0xe2U,
                                0x84U,  0x96U,  0xd1U,  0x91U,  0xd1U,  0x92U,  0xd1U,  0x93U,
                                0xd1U,  0x94U,  0xd1U,  0x95U,  0xd1U,  0x96U,  0xd1U,  0x97U,
                                0xd1U,  0x98U,  0xd1U,  0x99U,  0xd1U,  0x9aU,  0xd1U,  0x9bU,
                                0xd1U,  0x9cU,  0xc2U,  0xa7U,  0xd1U,  0x9eU,  0xd1U,  0x9fU,

                            };
uint8_t utf8_8859_6[199] =
                            {
								0x20U,	0x21U,	0x22U,	0x23U,	0xe2U,	0x82U,	0xaaU,	0x25U,	0x26U,	0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,

                                0xa0U,  0xc2U,  0xa4U,  0xd8U,  0x8cU,  0xc2U,  0xadU,  0xd8U,
                                0x9bU,  0xd8U,  0x9fU,  0xd8U,  0xa1U,  0xd8U,  0xa2U,  0xd8U,
                                0xa3U,  0xd8U,  0xa4U,  0xd8U,  0xa5U,  0xd8U,  0xa6U,  0xd8U,
                                0xa7U,  0xd8U,  0xa8U,  0xd8U,  0xa9U,  0xd8U,  0xaaU,  0xd8U,
                                0xabU,  0xd8U,  0xacU,  0xd8U,  0xadU,  0xd8U,  0xaeU,  0xd8U,
                                0xafU,  0xd8U,  0xb0U,  0xd8U,  0xb1U,  0xd8U,  0xb2U,  0xd8U,
                                0xb3U,  0xd8U,  0xb4U,  0xd8U,  0xb5U,  0xd8U,  0xb6U,  0xd8U,
                                0xb7U,  0xd8U,  0xb8U,  0xd8U,  0xb9U,  0xd8U,  0xbaU,  0xd9U,
                                0x80U,  0xd9U,  0x81U,  0xd9U,  0x82U,  0xd9U,  0x83U,  0xd9U,
                                0x84U,  0xd9U,  0x85U,  0xd9U,  0x86U,  0xd9U,  0x87U,  0xd9U,
                                0x88U,  0xd9U,  0x89U,  0xd9U,  0x8aU,  0xd9U,  0x8bU,  0xd9U,
                                0x8cU,  0xd9U,  0x8dU,  0xd9U,  0x8eU,  0xd9U,  0x8fU,  0xd9U,
                                0x90U,  0xd9U,  0x91U,  0xd9U,  0x92U,

                            };

uint8_t utf8_8859_7[278] =
                            {

                                0x20U,0x21U,0x22U,0x23U, 0x24U,0x25U,0x26U,0x27U,
                                0x28U,0x29U,0x2aU,0x2bU, 0x2cU,0x2dU,0x2eU,0x2fU,
                                0x30U,0x31U,0x32U,0x33U, 0x34U,0x35U,0x36U,0x37U,
                                0x38U,0x39U,0x3aU,0x3bU, 0x3cU,0x3dU,0x3eU,0x3fU,
                                0x40U,0x41U,0x42U,0x43U, 0x44U,0x45U,0x46U,0x47U,
                                0x48U,0x49U,0x4aU,0x4bU, 0x4cU,0x4dU,0x4eU,0x4fU,
                                0x50U,0x51U,0x52U,0x53U, 0x54U,0x55U,0x56U,0x57U,
                                0x58U,0x59U,0x5aU,0x5bU, 0x5cU,0x5dU,0x5eU,0x5fU,
                                0x60U,0x61U,0x62U,0x63U, 0x64U,0x65U,0x66U,0x67U,
                                0x68U,0x69U,0x6aU,0x6bU, 0x6cU,0x6dU,0x6eU,0x6fU,
                                0x70U,0x71U,0x72U,0x73U, 0x74U,0x75U,0x76U,0x77U,
                                0x78U,0x79U,0x7aU,0x7bU, 0x7cU,0x7dU,0x7eU,0xc2U,

                                0xa0U,0xe2U,0x80U,0x98U, 0xe2U,0x80U,0x99U,0xc2U,
                                0xa3U,0xc2U,0xa6U,0xc2U, 0xa7U,0xc2U,0xa8U,0xc2U,
                                0xa9U,0xc2U,0xabU,0xc2U, 0xacU,0xc2U,0xadU,0xe2U,
                                0x80U,0x95U,0xc2U,0xb0U, 0xc2U,0xb1U,0xc2U,0xb2U,
                                0xc2U,0xb3U,0xceU,0x84U, 0xceU,0x85U,0xceU,0x86U,
                                0xc2U,0xb7U,0xceU,0x88U, 0xceU,0x89U,0xceU,0x8aU,
                                0xc2U,0xbbU,0xceU,0x8cU, 0xc2U,0xbdU,0xceU,0x8eU,
                                0xceU,0x8fU,0xceU,0x90U, 0xceU,0x91U,0xceU,0x92U,
                                0xceU,0x93U,0xceU,0x94U, 0xceU,0x95U,0xceU,0x96U,
                                0xceU,0x97U,0xceU,0x98U, 0xceU,0x99U,0xceU,0x9aU,
                                0xceU,0x9bU,0xceU,0x9cU, 0xceU,0x9dU,0xceU,0x9eU,
                                0xceU,0x9fU,0xceU,0xa0U, 0xceU,0xa1U,0xceU,0xa3U,
                                0xceU,0xa4U,0xceU,0xa5U, 0xceU,0xa6U,0xceU,0xa7U,
                                0xceU,0xa8U,0xceU,0xa9U, 0xceU,0xaaU,0xceU,0xabU,
                                0xceU,0xacU,0xceU,0xadU, 0xceU,0xaeU,0xceU,0xafU,
                                0xceU,0xb0U,0xceU,0xb1U, 0xceU,0xb2U,0xceU,0xb3U,
                                0xceU,0xb4U,0xceU,0xb5U, 0xceU,0xb6U,0xceU,0xb7U,
                                0xceU,0xb8U,0xceU,0xb9U, 0xceU,0xbaU,0xceU,0xbbU,
                                0xceU,0xbcU,0xceU,0xbdU, 0xceU,0xbeU,0xceU,0xbfU,
                                0xcfU,0x80U,0xcfU,0x81U, 0xcfU,0x82U,0xcfU,0x83U,
                                0xcfU,0x84U,0xcfU,0x85U, 0xcfU,0x86U,0xcfU,0x87U,
                                0xcfU,0x88U,0xcfU,0x89U, 0xcfU,0x8aU,0xcfU,0x8bU,
                                0xcfU,0x8cU,0xcfU,0x8dU, 0xcfU,0x8eU,
                            };


uint8_t utf8_8859_8[214] =
                            {
								0x20U,	0x21U,	0x22U,	0x23U,	0xe2U,	0x82U,	0xaaU,	0x25U,	0x26U,	0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,

                                0xa0U,  0xc2U,  0xa2U,  0xc2U,  0xa3U,  0xc2U,  0xa4U,  0xc2U,
                                0xa5U,  0xc2U,  0xa6U,  0xc2U,  0xa7U,  0xc2U,  0xa8U,  0xc2U,
                                0xa9U,  0xc3U,  0x97U,  0xc2U,  0xabU,  0xc2U,  0xacU,  0xc2U,
                                0xadU,  0xc2U,  0xaeU,  0xc2U,  0xafU,  0xc2U,  0xb0U,  0xc2U,
                                0xb1U,  0xc2U,  0xb2U,  0xc2U,  0xb3U,  0xc2U,  0xb4U,  0xc2U,
                                0xb5U,  0xc2U,  0xb6U,  0xc2U,  0xb7U,  0xc2U,  0xb8U,  0xc2U,
                                0xb9U,  0xc3U,  0xb7U,  0xc2U,  0xbbU,  0xc2U,  0xbcU,  0xc2U,
                                0xbdU,  0xc2U,  0xbeU,  0xe2U,  0x80U,  0x97U,  0xd7U,  0x90U,
                                0xd7U,  0x91U,  0xd7U,  0x92U,  0xd7U,  0x93U,  0xd7U,  0x94U,
                                0xd7U,  0x95U,  0xd7U,  0x96U,  0xd7U,  0x97U,  0xd7U,  0x98U,
                                0xd7U,  0x99U,  0xd7U,  0x9aU,  0xd7U,  0x9bU,  0xd7U,  0x9cU,
                                0xd7U,  0x9dU,  0xd7U,  0x9eU,  0xd7U,  0x9fU,  0xd7U,  0xa0U,
                                0xd7U,  0xa1U,  0xd7U,  0xa2U,  0xd7U,  0xa3U,  0xd7U,  0xa4U,
                                0xd7U,  0xa5U,  0xd7U,  0xa6U,  0xd7U,  0xa7U,  0xd7U,  0xa8U,
                                0xd7U,  0xa9U,  0xd7U,  0xaaU,
                            };

uint8_t utf8_8859_9[287] =
                            {
                                0x20U,  0x21U,  0x22U,  0x23U,  0x24U,  0x25U,  0x26U,  0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,

                                0xa0U,  0xc2U,  0xa1U,  0xc2U,  0xa2U,  0xc2U,  0xa3U,  0xc2U,
                                0xa4U,  0xc2U,  0xa5U,  0xc2U,  0xa6U,  0xc2U,  0xa7U,  0xc2U,
                                0xa8U,  0xc2U,  0xa9U,  0xc2U,  0xaaU,  0xc2U,  0xabU,  0xc2U,
                                0xacU,  0xc2U,  0xadU,  0xc2U,  0xaeU,  0xc2U,  0xafU,  0xc2U,
                                0xb0U,  0xc2U,  0xb1U,  0xc2U,  0xb2U,  0xc2U,  0xb3U,  0xc2U,
                                0xb4U,  0xc2U,  0xb5U,  0xc2U,  0xb6U,  0xc2U,  0xb7U,  0xc2U,
                                0xb8U,  0xc2U,  0xb9U,  0xc2U,  0xbaU,  0xc2U,  0xbbU,  0xc2U,
                                0xbcU,  0xc2U,  0xbdU,  0xc2U,  0xbeU,  0xc2U,  0xbfU,  0xc3U,
                                0x80U,  0xc3U,  0x81U,  0xc3U,  0x82U,  0xc3U,  0x83U,  0xc3U,
                                0x84U,  0xc3U,  0x85U,  0xc3U,  0x86U,  0xc3U,  0x87U,  0xc3U,
                                0x88U,  0xc3U,  0x89U,  0xc3U,  0x8aU,  0xc3U,  0x8bU,  0xc3U,
                                0x8cU,  0xc3U,  0x8dU,  0xc3U,  0x8eU,  0xc3U,  0x8fU,  0xc4U,
                                0x9eU,  0xc3U,  0x91U,  0xc3U,  0x92U,  0xc3U,  0x93U,  0xc3U,
                                0x94U,  0xc3U,  0x95U,  0xc3U,  0x96U,  0xc3U,  0x97U,  0xc3U,
                                0x98U,  0xc3U,  0x99U,  0xc3U,  0x9aU,  0xc3U,  0x9bU,  0xc3U,
                                0x9cU,  0xc4U,  0xb0U,  0xc5U,  0x9eU,  0xc3U,  0x9fU,  0xc3U,
                                0xa0U,  0xc3U,  0xa1U,  0xc3U,  0xa2U,  0xc3U,  0xa3U,  0xc3U,
                                0xa4U,  0xc3U,  0xa5U,  0xc3U,  0xa6U,  0xc3U,  0xa7U,  0xc3U,
                                0xa8U,  0xc3U,  0xa9U,  0xc3U,  0xaaU,  0xc3U,  0xabU,  0xc3U,
                                0xacU,  0xc3U,  0xadU,  0xc3U,  0xaeU,  0xc3U,  0xafU,  0xc4U,
                                0x9fU,  0xc3U,  0xb1U,  0xc3U,  0xb2U,  0xc3U,  0xb3U,  0xc3U,
                                0xb4U,  0xc3U,  0xb5U,  0xc3U,  0xb6U,  0xc3U,  0xb7U,  0xc3U,
                                0xb8U,  0xc3U,  0xb9U,  0xc3U,  0xbaU,  0xc3U,  0xbbU,  0xc3U,
                                0xbcU,  0xc4U,  0xb1U,  0xc5U,  0x9fU,  0xc3U,  0xbfU,
                            };


uint8_t utf8_8859_10[288] =
                            {
                                0x20U,  0x21U,  0x22U,  0x23U,  0x24U,  0x25U,  0x26U,  0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,

                                0xa0U,  0xc4U,  0x84U,  0xc4U,  0x92U,  0xc4U,  0xa2U,  0xc4U,
                                0xaaU,  0xc4U,  0xa8U,  0xc4U,  0xb6U,  0xc2U,  0xa7U,  0xc4U,
                                0xbbU,  0xc4U,  0x90U,  0xc5U,  0xa0U,  0xc5U,  0xa6U,  0xc5U,
                                0xbdU,  0xc2U,  0xadU,  0xc5U,  0xaaU,  0xc5U,  0x8aU,  0xc2U,
                                0xb0U,  0xc4U,  0x85U,  0xc4U,  0x93U,  0xc4U,  0xa3U,  0xc4U,
                                0xabU,  0xc4U,  0xa9U,  0xc4U,  0xb7U,  0xc2U,  0xb7U,  0xc4U,
                                0xbcU,  0xc4U,  0x91U,  0xc5U,  0xa1U,  0xc5U,  0xa7U,  0xc5U,
                                0xbeU,  0xe2U,  0x80U,  0x95U,  0xc5U,  0xabU,  0xc5U,  0x8bU,
                                0xc4U,  0x80U,  0xc3U,  0x81U,  0xc3U,  0x82U,  0xc3U,  0x83U,
                                0xc3U,  0x84U,  0xc3U,  0x85U,  0xc3U,  0x86U,  0xc4U,  0xaeU,
                                0xc4U,  0x8cU,  0xc3U,  0x89U,  0xc4U,  0x98U,  0xc3U,  0x8bU,
                                0xc4U,  0x96U,  0xc3U,  0x8dU,  0xc3U,  0x8eU,  0xc3U,  0x8fU,
                                0xc3U,  0x90U,  0xc5U,  0x85U,  0xc5U,  0x8cU,  0xc3U,  0x93U,
                                0xc3U,  0x94U,  0xc3U,  0x95U,  0xc3U,  0x96U,  0xc5U,  0xa8U,
                                0xc3U,  0x98U,  0xc5U,  0xb2U,  0xc3U,  0x9aU,  0xc3U,  0x9bU,
                                0xc3U,  0x9cU,  0xc3U,  0x9dU,  0xc3U,  0x9eU,  0xc3U,  0x9fU,
                                0xc4U,  0x81U,  0xc3U,  0xa1U,  0xc3U,  0xa2U,  0xc3U,  0xa3U,
                                0xc3U,  0xa4U,  0xc3U,  0xa5U,  0xc3U,  0xa6U,  0xc4U,  0xafU,
                                0xc4U,  0x8dU,  0xc3U,  0xa9U,  0xc4U,  0x99U,  0xc3U,  0xabU,
                                0xc4U,  0x97U,  0xc3U,  0xadU,  0xc3U,  0xaeU,  0xc3U,  0xafU,
                                0xc3U,  0xb0U,  0xc5U,  0x86U,  0xc5U,  0x8dU,  0xc3U,  0xb3U,
                                0xc3U,  0xb4U,  0xc3U,  0xb5U,  0xc3U,  0xb6U,  0xc5U,  0xa9U,
                                0xc3U,  0xb8U,  0xc5U,  0xb3U,  0xc3U,  0xbaU,  0xc3U,  0xbbU,
                                0xc3U,  0xbcU,  0xc3U,  0xbdU,  0xc3U,  0xbeU,  0xc4U,  0xb8U,

                            };

uint8_t utf8_8859_14[309] =
                            {
                                0x20U,  0x21U,  0x22U,  0x23U,  0x24U,  0x25U,  0x26U,  0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,

                                0xa0U,  0xe1U,  0xb8U,  0x82U,  0xe1U,  0xb8U,  0x83U,  0xc2U,
                                0xa3U,  0xc4U,  0x8aU,  0xc4U,  0x8bU,  0xe1U,  0xb8U,  0x8aU,
                                0xc2U,  0xa7U,  0xe1U,  0xbaU,  0x80U,  0xc2U,  0xa9U,  0xe1U,
                                0xbaU,  0x82U,  0xe1U,  0xb8U,  0x8bU,  0xe1U,  0xbbU,  0xb2U,
                                0xc2U,  0xadU,  0xc2U,  0xaeU,  0xc5U,  0xb8U,  0xe1U,  0xb8U,
                                0x9eU,  0xe1U,  0xb8U,  0x9fU,  0xc4U,  0xa0U,  0xc4U,  0xa1U,
                                0xe1U,  0xb9U,  0x80U,  0xe1U,  0xb9U,  0x81U,  0xc2U,  0xb6U,
                                0xe1U,  0xb9U,  0x96U,  0xe1U,  0xbaU,  0x81U,  0xe1U,  0xb9U,
                                0x97U,  0xe1U,  0xbaU,  0x83U,  0xe1U,  0xb9U,  0xa0U,  0xe1U,
                                0xbbU,  0xb3U,  0xe1U,  0xbaU,  0x84U,  0xe1U,  0xbaU,  0x85U,
                                0xe1U,  0xb9U,  0xa1U,  0xc3U,  0x80U,  0xc3U,  0x81U,  0xc3U,
                                0x82U,  0xc3U,  0x83U,  0xc3U,  0x84U,  0xc3U,  0x85U,  0xc3U,
                                0x86U,  0xc3U,  0x87U,  0xc3U,  0x88U,  0xc3U,  0x89U,  0xc3U,
                                0x8aU,  0xc3U,  0x8bU,  0xc3U,  0x8cU,  0xc3U,  0x8dU,  0xc3U,
                                0x8eU,  0xc3U,  0x8fU,  0xc5U,  0xb4U,  0xc3U,  0x91U,  0xc3U,
                                0x92U,  0xc3U,  0x93U,  0xc3U,  0x94U,  0xc3U,  0x95U,  0xc3U,
                                0x96U,  0xe1U,  0xb9U,  0xaaU,  0xc3U,  0x98U,  0xc3U,  0x99U,
                                0xc3U,  0x9aU,  0xc3U,  0x9bU,  0xc3U,  0x9cU,  0xc3U,  0x9dU,
                                0xc5U,  0xb6U,  0xc3U,  0x9fU,  0xc3U,  0xa0U,  0xc3U,  0xa1U,
                                0xc3U,  0xa2U,  0xc3U,  0xa3U,  0xc3U,  0xa4U,  0xc3U,  0xa5U,
                                0xc3U,  0xa6U,  0xc3U,  0xa7U,  0xc3U,  0xa8U,  0xc3U,  0xa9U,
                                0xc3U,  0xaaU,  0xc3U,  0xabU,  0xc3U,  0xacU,  0xc3U,  0xadU,
                                0xc3U,  0xaeU,  0xc3U,  0xafU,  0xc5U,  0xb5U,  0xc3U,  0xb1U,
                                0xc3U,  0xb2U,  0xc3U,  0xb3U,  0xc3U,  0xb4U,  0xc3U,  0xb5U,
                                0xc3U,  0xb6U,  0xe1U,  0xb9U,  0xabU,  0xc3U,  0xb8U,  0xc3U,
                                0xb9U,  0xc3U,  0xbaU,  0xc3U,  0xbbU,  0xc3U,  0xbcU,  0xc3U,
                                0xbdU,  0xc5U,  0xb7U,  0xc3U,  0xbfU,

                            };


uint8_t utf8_8859_11[358] = {
                                0x20U,  0x21U,  0x22U,  0x23U,  0x24U,  0x25U,  0x26U,  0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,


                                0xa0U,  0xe0U,  0xb8U,  0x81U,  0xe0U,  0xb8U,  0x82U,  0xe0U,
                                0xb8U,  0x83U,  0xe0U,  0xb8U,  0x84U,  0xe0U,  0xb8U,  0x85U,
                                0xe0U,  0xb8U,  0x86U,  0xe0U,  0xb8U,  0x87U,  0xe0U,  0xb8U,
                                0x88U,  0xe0U,  0xb8U,  0x89U,  0xe0U,  0xb8U,  0x8aU,  0xe0U,
                                0xb8U,  0x8bU,  0xe0U,  0xb8U,  0x8cU,  0xe0U,  0xb8U,  0x8dU,
                                0xe0U,  0xb8U,  0x8eU,  0xe0U,  0xb8U,  0x8fU,  0xe0U,  0xb8U,
                                0x90U,  0xe0U,  0xb8U,  0x91U,  0xe0U,  0xb8U,  0x92U,  0xe0U,
                                0xb8U,  0x93U,  0xe0U,  0xb8U,  0x94U,  0xe0U,  0xb8U,  0x95U,
                                0xe0U,  0xb8U,  0x96U,  0xe0U,  0xb8U,  0x97U,  0xe0U,  0xb8U,
                                0x98U,  0xe0U,  0xb8U,  0x99U,  0xe0U,  0xb8U,  0x9aU,  0xe0U,
                                0xb8U,  0x9bU,  0xe0U,  0xb8U,  0x9cU,  0xe0U,  0xb8U,  0x9dU,
                                0xe0U,  0xb8U,  0x9eU,  0xe0U,  0xb8U,  0x9fU,  0xe0U,  0xb8U,
                                0xa0U,  0xe0U,  0xb8U,  0xa1U,  0xe0U,  0xb8U,  0xa2U,  0xe0U,
                                0xb8U,  0xa3U,  0xe0U,  0xb8U,  0xa4U,  0xe0U,  0xb8U,  0xa5U,
                                0xe0U,  0xb8U,  0xa6U,  0xe0U,  0xb8U,  0xa7U,  0xe0U,  0xb8U,
                                0xa8U,  0xe0U,  0xb8U,  0xa9U,  0xe0U,  0xb8U,  0xaaU,  0xe0U,
                                0xb8U,  0xabU,  0xe0U,  0xb8U,  0xacU,  0xe0U,  0xb8U,  0xadU,
                                0xe0U,  0xb8U,  0xaeU,  0xe0U,  0xb8U,  0xafU,  0xe0U,  0xb8U,
                                0xb0U,  0xe0U,  0xb8U,  0xb1U,  0xe0U,  0xb8U,  0xb2U,  0xe0U,
                                0xb8U,  0xb3U,  0xe0U,  0xb8U,  0xb4U,  0xe0U,  0xb8U,  0xb5U,
                                0xe0U,  0xb8U,  0xb6U,  0xe0U,  0xb8U,  0xb7U,  0xe0U,  0xb8U,
                                0xb8U,  0xe0U,  0xb8U,  0xb9U,  0xe0U,  0xb8U,  0xbaU,  0xe0U,
                                0xb8U,  0xbfU,  0xe0U,  0xb9U,  0x80U,  0xe0U,  0xb9U,  0x81U,
                                0xe0U,  0xb9U,  0x82U,  0xe0U,  0xb9U,  0x83U,  0xe0U,  0xb9U,
                                0x84U,  0xe0U,  0xb9U,  0x85U,  0xe0U,  0xb9U,  0x86U,  0xe0U,
                                0xb9U,  0x87U,  0xe0U,  0xb9U,  0x88U,  0xe0U,  0xb9U,  0x89U,
                                0xe0U,  0xb9U,  0x8aU,  0xe0U,  0xb9U,  0x8bU,  0xe0U,  0xb9U,
                                0x8cU,  0xe0U,  0xb9U,  0x8dU,  0xe0U,  0xb9U,  0x8eU,  0xe0U,
                                0xb9U,  0x8fU,  0xe0U,  0xb9U,  0x90U,  0xe0U,  0xb9U,  0x91U,
                                0xe0U,  0xb9U,  0x92U,  0xe0U,  0xb9U,  0x93U,  0xe0U,  0xb9U,
                                0x94U,  0xe0U,  0xb9U,  0x95U,  0xe0U,  0xb9U,  0x96U,  0xe0U,
                                0xb9U,  0x97U,  0xe0U,  0xb9U,  0x98U,  0xe0U,  0xb9U,  0x99U,
                                0xe0U,  0xb9U,  0x9aU,  0xe0U,  0xb9U,  0x9bU,


                            };


uint8_t utf8_8859_13[291]=  {
                                0x20U,  0x21U,  0x22U,  0x23U,  0x24U,  0x25U,  0x26U,  0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,

                                0xa0U,  0xe2U,  0x80U,  0x9dU,  0xc2U,  0xa2U,  0xc2U,  0xa3U,
                                0xc2U,  0xa4U,  0xe2U,  0x80U,  0x9eU,  0xc2U,  0xa6U,  0xc2U,
                                0xa7U,  0xc3U,  0x98U,  0xc2U,  0xa9U,  0xc5U,  0x96U,  0xc2U,
                                0xabU,  0xc2U,  0xacU,  0xc2U,  0xadU,  0xc2U,  0xaeU,  0xc3U,
                                0x86U,  0xc2U,  0xb0U,  0xc2U,  0xb1U,  0xc2U,  0xb2U,  0xc2U,
                                0xb3U,  0xe2U,  0x80U,  0x9cU,  0xc2U,  0xb5U,  0xc2U,  0xb6U,
                                0xc2U,  0xb7U,  0xc3U,  0xb8U,  0xc2U,  0xb9U,  0xc5U,  0x97U,
                                0xc2U,  0xbbU,  0xc2U,  0xbcU,  0xc2U,  0xbdU,  0xc2U,  0xbeU,
                                0xc3U,  0xa6U,  0xc4U,  0x84U,  0xc4U,  0xaeU,  0xc4U,  0x80U,
                                0xc4U,  0x86U,  0xc3U,  0x84U,  0xc3U,  0x85U,  0xc4U,  0x98U,
                                0xc4U,  0x92U,  0xc4U,  0x8cU,  0xc3U,  0x89U,  0xc5U,  0xb9U,
                                0xc4U,  0x96U,  0xc4U,  0xa2U,  0xc4U,  0xb6U,  0xc4U,  0xaaU,
                                0xc4U,  0xbbU,  0xc5U,  0xa0U,  0xc5U,  0x83U,  0xc5U,  0x85U,
                                0xc3U,  0x93U,  0xc5U,  0x8cU,  0xc3U,  0x95U,  0xc3U,  0x96U,
                                0xc3U,  0x97U,  0xc5U,  0xb2U,  0xc5U,  0x81U,  0xc5U,  0x9aU,
                                0xc5U,  0xaaU,  0xc3U,  0x9cU,  0xc5U,  0xbbU,  0xc5U,  0xbdU,
                                0xc3U,  0x9fU,  0xc4U,  0x85U,  0xc4U,  0xafU,  0xc4U,  0x81U,
                                0xc4U,  0x87U,  0xc3U,  0xa4U,  0xc3U,  0xa5U,  0xc4U,  0x99U,
                                0xc4U,  0x93U,  0xc4U,  0x8dU,  0xc3U,  0xa9U,  0xc5U,  0xbaU,
                                0xc4U,  0x97U,  0xc4U,  0xa3U,  0xc4U,  0xb7U,  0xc4U,  0xabU,
                                0xc4U,  0xbcU,  0xc5U,  0xa1U,  0xc5U,  0x84U,  0xc5U,  0x86U,
                                0xc3U,  0xb3U,  0xc5U,  0x8dU,  0xc3U,  0xb5U,  0xc3U,  0xb6U,
                                0xc3U,  0xb7U,  0xc5U,  0xb3U,  0xc5U,  0x82U,  0xc5U,  0x9bU,
                                0xc5U,  0xabU,  0xc3U,  0xbcU,  0xc5U,  0xbcU,  0xc5U,  0xbeU,
                                0xe2U,  0x80U,  0x99U,


                            };

uint8_t utf8_8859_15[288]=  {
                                0x20U,  0x21U,  0x22U,  0x23U,  0x24U,  0x25U,  0x26U,  0x27U,
                                0x28U,  0x29U,  0x2aU,  0x2bU,  0x2cU,  0x2dU,  0x2eU,  0x2fU,
                                0x30U,  0x31U,  0x32U,  0x33U,  0x34U,  0x35U,  0x36U,  0x37U,
                                0x38U,  0x39U,  0x3aU,  0x3bU,  0x3cU,  0x3dU,  0x3eU,  0x3fU,
                                0x40U,  0x41U,  0x42U,  0x43U,  0x44U,  0x45U,  0x46U,  0x47U,
                                0x48U,  0x49U,  0x4aU,  0x4bU,  0x4cU,  0x4dU,  0x4eU,  0x4fU,
                                0x50U,  0x51U,  0x52U,  0x53U,  0x54U,  0x55U,  0x56U,  0x57U,
                                0x58U,  0x59U,  0x5aU,  0x5bU,  0x5cU,  0x5dU,  0x5eU,  0x5fU,
                                0x60U,  0x61U,  0x62U,  0x63U,  0x64U,  0x65U,  0x66U,  0x67U,
                                0x68U,  0x69U,  0x6aU,  0x6bU,  0x6cU,  0x6dU,  0x6eU,  0x6fU,
                                0x70U,  0x71U,  0x72U,  0x73U,  0x74U,  0x75U,  0x76U,  0x77U,
                                0x78U,  0x79U,  0x7aU,  0x7bU,  0x7cU,  0x7dU,  0x7eU,  0xc2U,


                                0xa0U,  0xc2U,  0xa1U,  0xc2U,  0xa2U,  0xc2U,  0xa3U,  0xe2U,
                                0x82U,  0xacU,  0xc2U,  0xa5U,  0xc5U,  0xa0U,  0xc2U,  0xa7U,
                                0xc5U,  0xa1U,  0xc2U,  0xa9U,  0xc2U,  0xaaU,  0xc2U,  0xabU,
                                0xc2U,  0xacU,  0xc2U,  0xadU,  0xc2U,  0xaeU,  0xc2U,  0xafU,
                                0xc2U,  0xb0U,  0xc2U,  0xb1U,  0xc2U,  0xb2U,  0xc2U,  0xb3U,
                                0xc5U,  0xbdU,  0xc2U,  0xb5U,  0xc2U,  0xb6U,  0xc2U,  0xb7U,
                                0xc5U,  0xbeU,  0xc2U,  0xb9U,  0xc2U,  0xbaU,  0xc2U,  0xbbU,
                                0xc5U,  0x92U,  0xc5U,  0x93U,  0xc5U,  0xb8U,  0xc2U,  0xbfU,
                                0xc3U,  0x80U,  0xc3U,  0x81U,  0xc3U,  0x82U,  0xc3U,  0x83U,
                                0xc3U,  0x84U,  0xc3U,  0x85U,  0xc3U,  0x86U,  0xc3U,  0x87U,
                                0xc3U,  0x88U,  0xc3U,  0x89U,  0xc3U,  0x8aU,  0xc3U,  0x8bU,
                                0xc3U,  0x8cU,  0xc3U,  0x8dU,  0xc3U,  0x8eU,  0xc3U,  0x8fU,
                                0xc3U,  0x90U,  0xc3U,  0x91U,  0xc3U,  0x92U,  0xc3U,  0x93U,
                                0xc3U,  0x94U,  0xc3U,  0x95U,  0xc3U,  0x96U,  0xc3U,  0x97U,
                                0xc3U,  0x98U,  0xc3U,  0x99U,  0xc3U,  0x9aU,  0xc3U,  0x9bU,
                                0xc3U,  0x9cU,  0xc3U,  0x9dU,  0xc3U,  0x9eU,  0xc3U,  0x9fU,
                                0xc3U,  0xa0U,  0xc3U,  0xa1U,  0xc3U,  0xa2U,  0xc3U,  0xa3U,
                                0xc3U,  0xa4U,  0xc3U,  0xa5U,  0xc3U,  0xa6U,  0xc3U,  0xa7U,
                                0xc3U,  0xa8U,  0xc3U,  0xa9U,  0xc3U,  0xaaU,  0xc3U,  0xabU,
                                0xc3U,  0xacU,  0xc3U,  0xadU,  0xc3U,  0xaeU,  0xc3U,  0xafU,
                                0xc3U,  0xb0U,  0xc3U,  0xb1U,  0xc3U,  0xb2U,  0xc3U,  0xb3U,
                                0xc3U,  0xb4U,  0xc3U,  0xb5U,  0xc3U,  0xb6U,  0xc3U,  0xb7U,
                                0xc3U,  0xb8U,  0xc3U,  0xb9U,  0xc3U,  0xbaU,  0xc3U,  0xbbU,
                                0xc3U,  0xbcU,  0xc3U,  0xbdU,  0xc3U,  0xbeU,  0xc3U,  0xbfU,

                            };


/* 8859-5,8859-6,8859-7,8859-8,8859-9,8859-10,8859-14 -> to UTF16 conversion LookUp table */
uint8_t utf16_8859_5[382] =
{
	 0x20U,0x00U, 0x21U,0x00U, 0x22U,0x00U, 0x23U,0x00U, 0xaaU,0x20U, 0x25U,0x00U, 0x26U,0x00U, 0x27U,0x00U,
     0x28U,0x00U, 0x29U,0x00U, 0x2aU,0x00U, 0x2bU,0x00U, 0x2cU,0x00U, 0x2dU,0x00U, 0x2eU,0x00U, 0x2fU,0x00U,
     0x30U,0x00U, 0x31U,0x00U, 0x32U,0x00U, 0x33U,0x00U, 0x34U,0x00U, 0x35U,0x00U, 0x36U,0x00U, 0x37U,0x00U,
     0x38U,0x00U, 0x39U,0x00U, 0x3aU,0x00U, 0x3bU,0x00U, 0x3cU,0x00U, 0x3dU,0x00U, 0x3eU,0x00U, 0x3fU,0x00U,
     0x40U,0x00U, 0x41U,0x00U, 0x42U,0x00U, 0x43U,0x00U, 0x44U,0x00U, 0x45U,0x00U, 0x46U,0x00U, 0x47U,0x00U,
     0x48U,0x00U, 0x49U,0x00U, 0x4aU,0x00U, 0x4bU,0x00U, 0x4cU,0x00U, 0x4dU,0x00U, 0x4eU,0x00U, 0x4fU,0x00U,
     0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,0x00U,
     0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,0x00U,
     0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,0x00U,
     0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,0x00U,
     0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,0x00U,
     0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,0x00U,


     0x01U,0x04U, 0x02U,0x04U, 0x03U,0x04U, 0x04U,0x04U, 0x05U,0x04U, 0x06U,0x04U, 0x07U,0x04U, 0x08U,0x04U,
     0x09U,0x04U, 0x0aU,0x04U, 0x0bU,0x04U, 0x0cU,0x04U, 0xadU,0x00U, 0x0eU,0x04U, 0x0fU,0x04U, 0x10U,0x04U,
     0x11U,0x04U, 0x12U,0x04U, 0x13U,0x04U, 0x14U,0x04U, 0x15U,0x04U, 0x16U,0x04U, 0x17U,0x04U, 0x18U,0x04U,
     0x19U,0x04U, 0x1aU,0x04U, 0x1bU,0x04U, 0x1cU,0x04U, 0x1dU,0x04U, 0x1eU,0x04U, 0x1fU,0x04U, 0x20U,0x04U,
     0x21U,0x04U, 0x22U,0x04U, 0x23U,0x04U, 0x24U,0x04U, 0x25U,0x04U, 0x26U,0x04U, 0x27U,0x04U, 0x28U,0x04U,
     0x29U,0x04U, 0x2aU,0x04U, 0x2bU,0x04U, 0x2cU,0x04U, 0x2dU,0x04U, 0x2eU,0x04U, 0x2fU,0x04U, 0x30U,0x04U,
     0x31U,0x04U, 0x32U,0x04U, 0x33U,0x04U, 0x34U,0x04U, 0x35U,0x04U, 0x36U,0x04U, 0x37U,0x04U, 0x38U,0x04U,
     0x39U,0x04U, 0x3aU,0x04U, 0x3bU,0x04U, 0x3cU,0x04U, 0x3dU,0x04U, 0x3eU,0x04U, 0x3fU,0x04U, 0x40U,0x04U,
     0x41U,0x04U, 0x42U,0x04U, 0x43U,0x04U, 0x44U,0x04U, 0x45U,0x04U, 0x46U,0x04U, 0x47U,0x04U, 0x48U,0x04U,
     0x49U,0x04U, 0x4aU,0x04U, 0x4bU,0x04U, 0x4cU,0x04U, 0x4dU,0x04U, 0x4eU,0x04U, 0x4fU,0x04U, 0x16U,0x21U,
     0x51U,0x04U, 0x52U,0x04U, 0x53U,0x04U, 0x54U,0x04U, 0x55U,0x04U, 0x56U,0x04U, 0x57U,0x04U, 0x58U,0x04U,
     0x59U,0x04U, 0x5aU,0x04U, 0x5bU,0x04U, 0x5cU,0x04U, 0xa7U,0x00U, 0x5eU,0x04U, 0x5fU,0x04U,
};


uint8_t utf16_8859_6[292] =
{
	 0x20U,0x00U, 0x21U,0x00U, 0x22U,0x00U, 0x23U,0x00U, 0xaaU,0x20U, 0x25U,0x00U, 0x26U,0x00U, 0x27U,0x00U,
     0x28U,0x00U, 0x29U,0x00U, 0x2aU,0x00U, 0x2bU,0x00U, 0x2cU,0x00U, 0x2dU,0x00U, 0x2eU,0x00U, 0x2fU,0x00U,
     0x30U,0x00U, 0x31U,0x00U, 0x32U,0x00U, 0x33U,0x00U, 0x34U,0x00U, 0x35U,0x00U, 0x36U,0x00U, 0x37U,0x00U,
     0x38U,0x00U, 0x39U,0x00U, 0x3aU,0x00U, 0x3bU,0x00U, 0x3cU,0x00U, 0x3dU,0x00U, 0x3eU,0x00U, 0x3fU,0x00U,
     0x40U,0x00U, 0x41U,0x00U, 0x42U,0x00U, 0x43U,0x00U, 0x44U,0x00U, 0x45U,0x00U, 0x46U,0x00U, 0x47U,0x00U,
     0x48U,0x00U, 0x49U,0x00U, 0x4aU,0x00U, 0x4bU,0x00U, 0x4cU,0x00U, 0x4dU,0x00U, 0x4eU,0x00U, 0x4fU,0x00U,
     0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,0x00U,
     0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,0x00U,
     0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,0x00U,
     0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,0x00U,
     0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,0x00U,
     0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,0x00U,

     0xa4U,0x00U, 0x0cU,0x06U, 0xadU,0x00U, 0x1bU,0x06U, 0x1fU,0x06U, 0x21U,0x06U, 0x22U,0x06U, 0x23U,0x06U,
     0x24U,0x06U, 0x25U,0x06U, 0x26U,0x06U, 0x27U,0x06U, 0x28U,0x06U, 0x29U,0x06U, 0x2aU,0x06U, 0x2bU,0x06U,
     0x2cU,0x06U, 0x2dU,0x06U, 0x2eU,0x06U, 0x2fU,0x06U, 0x30U,0x06U, 0x31U,0x06U, 0x32U,0x06U, 0x33U,0x06U,
     0x34U,0x06U, 0x35U,0x06U, 0x36U,0x06U, 0x37U,0x06U, 0x38U,0x06U, 0x39U,0x06U, 0x3aU,0x06U, 0x40U,0x06U,
     0x41U,0x06U, 0x42U,0x06U, 0x43U,0x06U, 0x44U,0x06U, 0x45U,0x06U, 0x46U,0x06U, 0x47U,0x06U, 0x48U,0x06U,
     0x49U,0x06U, 0x4aU,0x06U, 0x4bU,0x06U, 0x4cU,0x06U, 0x4dU,0x06U, 0x4eU,0x06U, 0x4fU,0x06U, 0x50U,0x06U,
     0x51U,0x06U, 0x52U,0x06U,
};

uint8_t utf16_8859_7[370] =
{
     0x20U,0x00U, 0x21U,0x00U, 0x22U,0x00U, 0x23U,0x00U, 0x24U,0x00U, 0x25U,0x00U, 0x26U,0x00U, 0x27U,0x00U,
     0x28U,0x00U, 0x29U,0x00U, 0x2aU,0x00U, 0x2bU,0x00U, 0x2cU,0x00U, 0x2dU,0x00U, 0x2eU,0x00U, 0x2fU,0x00U,
     0x30U,0x00U, 0x31U,0x00U, 0x32U,0x00U, 0x33U,0x00U, 0x34U,0x00U, 0x35U,0x00U, 0x36U,0x00U, 0x37U,0x00U,
     0x38U,0x00U, 0x39U,0x00U, 0x3aU,0x00U, 0x3bU,0x00U, 0x3cU,0x00U, 0x3dU,0x00U, 0x3eU,0x00U, 0x3fU,0x00U,
     0x40U,0x00U, 0x41U,0x00U, 0x42U,0x00U, 0x43U,0x00U, 0x44U,0x00U, 0x45U,0x00U, 0x46U,0x00U, 0x47U,0x00U,
     0x48U,0x00U, 0x49U,0x00U, 0x4aU,0x00U, 0x4bU,0x00U, 0x4cU,0x00U, 0x4dU,0x00U, 0x4eU,0x00U, 0x4fU,0x00U,
     0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,0x00U,
     0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,0x00U,
     0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,0x00U,
     0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,0x00U,
     0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,0x00U,
     0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,0x00U,

     0x18U,0x20U, 0x19U,0x20U, 0xa3U,0x00U, 0xa6U,0x00U, 0xa7U,0x00U, 0xa8U,0x00U, 0xa9U,0x00U, 0xabU,0x00U,
     0xacU,0x00U, 0xadU,0x00U, 0x15U,0x20U, 0xb0U,0x00U, 0xb1U,0x00U, 0xb2U,0x00U, 0xb3U,0x00U, 0x84U,0x03U,
     0x85U,0x03U, 0x86U,0x03U, 0xb7U,0x00U, 0x88U,0x03U, 0x89U,0x03U, 0x8aU,0x03U, 0xbbU,0x00U, 0x8cU,0x03U,
     0xbdU,0x00U, 0x8eU,0x03U, 0x8fU,0x03U, 0x90U,0x03U, 0x91U,0x03U, 0x92U,0x03U, 0x93U,0x03U, 0x94U,0x03U,
     0x95U,0x03U, 0x96U,0x03U, 0x97U,0x03U, 0x98U,0x03U, 0x99U,0x03U, 0x9aU,0x03U, 0x9bU,0x03U, 0x9cU,0x03U,
     0x9dU,0x03U, 0x9eU,0x03U, 0x9fU,0x03U, 0xa0U,0x03U, 0xa1U,0x03U, 0xa3U,0x03U, 0xa4U,0x03U, 0xa5U,0x03U,
     0xa6U,0x03U, 0xa7U,0x03U, 0xa8U,0x03U, 0xa9U,0x03U, 0xaaU,0x03U, 0xabU,0x03U, 0xacU,0x03U, 0xadU,0x03U,
     0xaeU,0x03U, 0xafU,0x03U, 0xb0U,0x03U, 0xb1U,0x03U, 0xb2U,0x03U, 0xb3U,0x03U, 0xb4U,0x03U, 0xb5U,0x03U,
     0xb6U,0x03U, 0xb7U,0x03U, 0xb8U,0x03U, 0xb9U,0x03U, 0xbaU,0x03U, 0xbbU,0x03U, 0xbcU,0x03U, 0xbdU,0x03U,
     0xbeU,0x03U, 0xbfU,0x03U, 0xc0U,0x03U, 0xc1U,0x03U, 0xc2U,0x03U, 0xc3U,0x03U, 0xc4U,0x03U, 0xc5U,0x03U,
     0xc6U,0x03U, 0xc7U,0x03U, 0xc8U,0x03U, 0xc9U,0x03U, 0xcaU,0x03U, 0xcbU,0x03U, 0xccU,0x03U, 0xcdU,0x03U,
     0xceU,0x03U,
};

uint8_t utf16_8859_8[306] =
{
	 0x20U,0x00U, 0x21U,0x00U, 0x22U,0x00U, 0x23U,0x00U, 0xaaU,0x20U, 0x25U,0x00U, 0x26U,0x00U, 0x27U,0x00U,
     0x28U,0x00U, 0x29U,0x00U, 0x2aU,0x00U, 0x2bU,0x00U, 0x2cU,0x00U, 0x2dU,0x00U, 0x2eU,0x00U, 0x2fU,0x00U,
     0x30U,0x00U, 0x31U,0x00U, 0x32U,0x00U, 0x33U,0x00U, 0x34U,0x00U, 0x35U,0x00U, 0x36U,0x00U, 0x37U,0x00U,
     0x38U,0x00U, 0x39U,0x00U, 0x3aU,0x00U, 0x3bU,0x00U, 0x3cU,0x00U, 0x3dU,0x00U, 0x3eU,0x00U, 0x3fU,0x00U,
     0x40U,0x00U, 0x41U,0x00U, 0x42U,0x00U, 0x43U,0x00U, 0x44U,0x00U, 0x45U,0x00U, 0x46U,0x00U, 0x47U,0x00U,
     0x48U,0x00U, 0x49U,0x00U, 0x4aU,0x00U, 0x4bU,0x00U, 0x4cU,0x00U, 0x4dU,0x00U, 0x4eU,0x00U, 0x4fU,0x00U,
     0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,0x00U,
     0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,0x00U,
     0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,0x00U,
     0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,0x00U,
     0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,0x00U,
     0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,0x00U,

     0xa2U,0x00U, 0xa3U,0x00U, 0xa4U,0x00U, 0xa5U,0x00U, 0xa6U,0x00U, 0xa7U,0x00U, 0xa8U,0x00U, 0xa9U,0x00U,
     0xd7U,0x00U, 0xabU,0x00U, 0xacU,0x00U, 0xadU,0x00U, 0xaeU,0x00U, 0xafU,0x00U, 0xb0U,0x00U, 0xb1U,0x00U,
     0xb2U,0x00U, 0xb3U,0x00U, 0xb4U,0x00U, 0xb5U,0x00U, 0xb6U,0x00U, 0xb7U,0x00U, 0xb8U,0x00U, 0xb9U,0x00U,
     0xf7U,0x00U, 0xbbU,0x00U, 0xbcU,0x00U, 0xbdU,0x00U, 0xbeU,0x00U, 0x17U,0x20U, 0xd0U,0x05U, 0xd1U,0x05U,
     0xd2U,0x05U, 0xd3U,0x05U, 0xd4U,0x05U, 0xd5U,0x05U, 0xd6U,0x05U, 0xd7U,0x05U, 0xd8U,0x05U, 0xd9U,0x05U,
     0xdaU,0x05U, 0xdbU,0x05U, 0xdcU,0x05U, 0xddU,0x05U, 0xdeU,0x05U, 0xdfU,0x05U, 0xe0U,0x05U, 0xe1U,0x05U,
     0xe2U,0x05U, 0xe3U,0x05U, 0xe4U,0x05U, 0xe5U,0x05U, 0xe6U,0x05U, 0xe7U,0x05U, 0xe8U,0x05U, 0xe9U,0x05U,
     0xeaU,0x05U,
};

uint8_t utf16_8859_9[382] =
{
     0x20U,0x00U, 0x21U,0x00U, 0x22U,0x00U, 0x23U,0x00U, 0x24U,0x00U, 0x25U,0x00U, 0x26U,0x00U, 0x27U,0x00U,
     0x28U,0x00U, 0x29U,0x00U, 0x2aU,0x00U, 0x2bU,0x00U, 0x2cU,0x00U, 0x2dU,0x00U, 0x2eU,0x00U, 0x2fU,0x00U,
     0x30U,0x00U, 0x31U,0x00U, 0x32U,0x00U, 0x33U,0x00U, 0x34U,0x00U, 0x35U,0x00U, 0x36U,0x00U, 0x37U,0x00U,
     0x38U,0x00U, 0x39U,0x00U, 0x3aU,0x00U, 0x3bU,0x00U, 0x3cU,0x00U, 0x3dU,0x00U, 0x3eU,0x00U, 0x3fU,0x00U,
     0x40U,0x00U, 0x41U,0x00U, 0x42U,0x00U, 0x43U,0x00U, 0x44U,0x00U, 0x45U,0x00U, 0x46U,0x00U, 0x47U,0x00U,
     0x48U,0x00U, 0x49U,0x00U, 0x4aU,0x00U, 0x4bU,0x00U, 0x4cU,0x00U, 0x4dU,0x00U, 0x4eU,0x00U, 0x4fU,0x00U,
     0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,0x00U,
     0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,0x00U,
     0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,0x00U,
     0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,0x00U,
     0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,0x00U,
     0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,0x00U,

     0xa1U,0x00U, 0xa2U,0x00U, 0xa3U,0x00U, 0xa4U,0x00U, 0xa5U,0x00U, 0xa6U,0x00U, 0xa7U,0x00U, 0xa8U,0x00U,
     0xa9U,0x00U, 0xaaU,0x00U, 0xabU,0x00U, 0xacU,0x00U, 0xadU,0x00U, 0xaeU,0x00U, 0xafU,0x00U, 0xb0U,0x00U,
     0xb1U,0x00U, 0xb2U,0x00U, 0xb3U,0x00U, 0xb4U,0x00U, 0xb5U,0x00U, 0xb6U,0x00U, 0xb7U,0x00U, 0xb8U,0x00U,
     0xb9U,0x00U, 0xbaU,0x00U, 0xbbU,0x00U, 0xbcU,0x00U, 0xbdU,0x00U, 0xbeU,0x00U, 0xbfU,0x00U, 0xc0U,0x00U,
     0xc1U,0x00U, 0xc2U,0x00U, 0xc3U,0x00U, 0xc4U,0x00U, 0xc5U,0x00U, 0xc6U,0x00U, 0xc7U,0x00U, 0xc8U,0x00U,
     0xc9U,0x00U, 0xcaU,0x00U, 0xcbU,0x00U, 0xccU,0x00U, 0xcdU,0x00U, 0xceU,0x00U, 0xcfU,0x00U, 0x1eU,0x01U,
     0xd1U,0x00U, 0xd2U,0x00U, 0xd3U,0x00U, 0xd4U,0x00U, 0xd5U,0x00U, 0xd6U,0x00U, 0xd7U,0x00U, 0xd8U,0x00U,
     0xd9U,0x00U, 0xdaU,0x00U, 0xdbU,0x00U, 0xdcU,0x00U, 0x30U,0x01U, 0x5eU,0x01U, 0xdfU,0x00U, 0xe0U,0x00U,
     0xe1U,0x00U, 0xe2U,0x00U, 0xe3U,0x00U, 0xe4U,0x00U, 0xe5U,0x00U, 0xe6U,0x00U, 0xe7U,0x00U, 0xe8U,0x00U,
     0xe9U,0x00U, 0xeaU,0x00U, 0xebU,0x00U, 0xecU,0x00U, 0xedU,0x00U, 0xeeU,0x00U, 0xefU,0x00U, 0x1fU,0x01U,
     0xf1U,0x00U, 0xf2U,0x00U, 0xf3U,0x00U, 0xf4U,0x00U, 0xf5U,0x00U, 0xf6U,0x00U, 0xf7U,0x00U, 0xf8U,0x00U,
     0xf9U,0x00U, 0xfaU,0x00U, 0xfbU,0x00U, 0xfcU,0x00U, 0x31U,0x01U, 0x5fU,0x01U, 0xffU,0x00U,
};

uint8_t utf16_8859_10[382] =
{
     0x20U,0x00U, 0x21U,0x00U, 0x22U,0x00U, 0x23U,0x00U, 0x24U,0x00U, 0x25U,0x00U, 0x26U,0x00U, 0x27U,0x00U,
     0x28U,0x00U, 0x29U,0x00U, 0x2aU,0x00U, 0x2bU,0x00U, 0x2cU,0x00U, 0x2dU,0x00U, 0x2eU,0x00U, 0x2fU,0x00U,
     0x30U,0x00U, 0x31U,0x00U, 0x32U,0x00U, 0x33U,0x00U, 0x34U,0x00U, 0x35U,0x00U, 0x36U,0x00U, 0x37U,0x00U,
     0x38U,0x00U, 0x39U,0x00U, 0x3aU,0x00U, 0x3bU,0x00U, 0x3cU,0x00U, 0x3dU,0x00U, 0x3eU,0x00U, 0x3fU,0x00U,
     0x40U,0x00U, 0x41U,0x00U, 0x42U,0x00U, 0x43U,0x00U, 0x44U,0x00U, 0x45U,0x00U, 0x46U,0x00U, 0x47U,0x00U,
     0x48U,0x00U, 0x49U,0x00U, 0x4aU,0x00U, 0x4bU,0x00U, 0x4cU,0x00U, 0x4dU,0x00U, 0x4eU,0x00U, 0x4fU,0x00U,
     0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,0x00U,
     0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,0x00U,
     0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,0x00U,
     0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,0x00U,
     0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,0x00U,
     0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,0x00U,


     0x04U,0x01U, 0x12U,0x01U, 0x22U,0x01U, 0x2aU,0x01U, 0x28U,0x01U, 0x36U,0x01U, 0xa7U,0x00U, 0x3bU,0x01U,
     0x10U,0x01U, 0x60U,0x01U, 0x66U,0x01U, 0x7dU,0x01U, 0xadU,0x00U, 0x6aU,0x01U, 0x4aU,0x01U, 0xb0U,0x00U,
     0x05U,0x01U, 0x13U,0x01U, 0x23U,0x01U, 0x2bU,0x01U, 0x29U,0x01U, 0x37U,0x01U, 0xb7U,0x00U, 0x3cU,0x01U,
     0x11U,0x01U, 0x61U,0x01U, 0x67U,0x01U, 0x7eU,0x01U, 0x15U,0x20U, 0x6bU,0x01U, 0x4bU,0x01U, 0x00U,0x01U,
     0xc1U,0x00U, 0xc2U,0x00U, 0xc3U,0x00U, 0xc4U,0x00U, 0xc5U,0x00U, 0xc6U,0x00U, 0x2eU,0x01U, 0x0cU,0x01U,
     0xc9U,0x00U, 0x18U,0x01U, 0xcbU,0x00U, 0x16U,0x01U, 0xcdU,0x00U, 0xceU,0x00U, 0xcfU,0x00U, 0xd0U,0x00U,
     0x45U,0x01U, 0x4cU,0x01U, 0xd3U,0x00U, 0xd4U,0x00U, 0xd5U,0x00U, 0xd6U,0x00U, 0x68U,0x01U, 0xd8U,0x00U,
     0x72U,0x01U, 0xdaU,0x00U, 0xdbU,0x00U, 0xdcU,0x00U, 0xddU,0x00U, 0xdeU,0x00U, 0xdfU,0x00U, 0x01U,0x01U,
     0xe1U,0x00U, 0xe2U,0x00U, 0xe3U,0x00U, 0xe4U,0x00U, 0xe5U,0x00U, 0xe6U,0x00U, 0x2fU,0x01U, 0x0dU,0x01U,
     0xe9U,0x00U, 0x19U,0x01U, 0xebU,0x00U, 0x17U,0x01U, 0xedU,0x00U, 0xeeU,0x00U, 0xefU,0x00U, 0xf0U,0x00U,
     0x46U,0x01U, 0x4dU,0x01U, 0xf3U,0x00U, 0xf4U,0x00U, 0xf5U,0x00U, 0xf6U,0x00U, 0x69U,0x01U, 0xf8U,0x00U,
     0x73U,0x01U, 0xfaU,0x00U, 0xfbU,0x00U, 0xfcU,0x00U, 0xfdU,0x00U, 0xfeU,0x00U, 0x38U,0x01U,
};

uint8_t utf16_8859_14[382] =
{
     0x20U,0x00U, 0x21U,0x00U, 0x22U,0x00U, 0x23U,0x00U, 0x24U,0x00U, 0x25U,0x00U, 0x26U,0x00U, 0x27U,0x00U,
     0x28U,0x00U, 0x29U,0x00U, 0x2aU,0x00U, 0x2bU,0x00U, 0x2cU,0x00U, 0x2dU,0x00U, 0x2eU,0x00U, 0x2fU,0x00U,
     0x30U,0x00U, 0x31U,0x00U, 0x32U,0x00U, 0x33U,0x00U, 0x34U,0x00U, 0x35U,0x00U, 0x36U,0x00U, 0x37U,0x00U,
     0x38U,0x00U, 0x39U,0x00U, 0x3aU,0x00U, 0x3bU,0x00U, 0x3cU,0x00U, 0x3dU,0x00U, 0x3eU,0x00U, 0x3fU,0x00U,
     0x40U,0x00U, 0x41U,0x00U, 0x42U,0x00U, 0x43U,0x00U, 0x44U,0x00U, 0x45U,0x00U, 0x46U,0x00U, 0x47U,0x00U,
     0x48U,0x00U, 0x49U,0x00U, 0x4aU,0x00U, 0x4bU,0x00U, 0x4cU,0x00U, 0x4dU,0x00U, 0x4eU,0x00U, 0x4fU,0x00U,
     0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,0x00U,
     0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,0x00U,
     0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,0x00U,
     0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,0x00U,
     0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,0x00U,
     0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,0x00U,

     0x02U,0x1eU, 0x03U,0x1eU, 0xa3U,0x00U, 0x0aU,0x01U, 0x0bU,0x01U, 0x0aU,0x1eU, 0xa7U,0x00U, 0x80U,0x1eU,
     0xa9U,0x00U, 0x82U,0x1eU, 0x0bU,0x1eU, 0xf2U,0x1eU, 0xadU,0x00U, 0xaeU,0x00U, 0x78U,0x01U, 0x1eU,0x1eU,
     0x1fU,0x1eU, 0x20U,0x01U, 0x21U,0x01U, 0x40U,0x1eU, 0x41U,0x1eU, 0xb6U,0x00U, 0x56U,0x1eU, 0x81U,0x1eU,
     0x57U,0x1eU, 0x83U,0x1eU, 0x60U,0x1eU, 0xf3U,0x1eU, 0x84U,0x1eU, 0x85U,0x1eU, 0x61U,0x1eU, 0xc0U,0x00U,
     0xc1U,0x00U, 0xc2U,0x00U, 0xc3U,0x00U, 0xc4U,0x00U, 0xc5U,0x00U, 0xc6U,0x00U, 0xc7U,0x00U, 0xc8U,0x00U,
     0xc9U,0x00U, 0xcaU,0x00U, 0xcbU,0x00U, 0xccU,0x00U, 0xcdU,0x00U, 0xceU,0x00U, 0xcfU,0x00U, 0x74U,0x01U,
     0xd1U,0x00U, 0xd2U,0x00U, 0xd3U,0x00U, 0xd4U,0x00U, 0xd5U,0x00U, 0xd6U,0x00U, 0x6aU,0x1eU, 0xd8U,0x00U,
     0xd9U,0x00U, 0xdaU,0x00U, 0xdbU,0x00U, 0xdcU,0x00U, 0xddU,0x00U, 0x76U,0x01U, 0xdfU,0x00U, 0xe0U,0x00U,
     0xe1U,0x00U, 0xe2U,0x00U, 0xe3U,0x00U, 0xe4U,0x00U, 0xe5U,0x00U, 0xe6U,0x00U, 0xe7U,0x00U, 0xe8U,0x00U,
     0xe9U,0x00U, 0xeaU,0x00U, 0xebU,0x00U, 0xecU,0x00U, 0xedU,0x00U, 0xeeU,0x00U, 0xefU,0x00U, 0x75U,0x01U,
     0xf1U,0x00U, 0xf2U,0x00U, 0xf3U,0x00U, 0xf4U,0x00U, 0xf5U,0x00U, 0xf6U,0x00U, 0x6bU,0x1eU, 0xf8U,0x00U,
     0xf9U,0x00U, 0xfaU,0x00U, 0xfbU,0x00U, 0xfcU,0x00U, 0xfdU,0x00U, 0x77U,0x01U, 0xffU,0x00U,
};

uint8_t utf16_iso6937[36]=
{
    0x50U,0x00U,0x52U,0x00U,0x41U,0x00U,0x56U,0x00U,0x45U,0x00U,0x45U,0x00U,
    0x4eU,0x00U,0x20U,0x00U,0x4bU,0x00U,0x55U,0x00U,0x4dU,0x00U,0x41U,0x00U,
	0x52U,0x00U,0xC1U,0x00U,0x61U,0x00U,0xC3U,0x00U,0x62U,0x00U,0x63U,0x00U,
};

uint8_t iso6937_utf8[20]=
{
	0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
	0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,
	0xacU,0xafU,0xc2U,0xd0U,
};

uint8_t iso8859_4_utf8[24]=
{
	0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
	0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,
	0xa1U,0xa6U,0xa9U,0xb5U,0xcdU,0xd8U,0xe0U,0xf5U,
};


uint8_t iso8859_5_utf8[141]=
{
	0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
	0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
	0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
	0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
	0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
	0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
	0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
	0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
	0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
};

uint8_t iso8859_6_utf8[97]=
{
	0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
	0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
	0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
	0xA4U,0xACU,0xADU,0xBBU,0xBFU,0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,
	0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xE0U,
	0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
	0xF1U,0x24U,
};

uint8_t iso8859_8_utf8[104]=
{
	0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
	0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
	0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
	0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xB0U,
	0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xDFU,0xE0U,
	0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
	0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,
};

uint8_t iso8859_9_utf8[142]=
{
	0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
	0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
	0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
	0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
	0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
	0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
	0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
	0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
	0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
};

uint8_t iso8859_6_utf16[64]=
{
	0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
	0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
	0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
	0xA4U,0xACU,0xADU,0xBBU,0xBFU,0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,
};


testString tString[] =
{
    {
        43U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
        }/*tString[0]*/
    },

    {
        43U,
        (uint8_t)SYSTEMSTRING_ENCODING_UTF8,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
        }/*tString[1]*/
    },

    {
        88U,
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
        }/*tString[2]*/
    },

    {
        83U,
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
        }/*tString[3]*/
    },

    {
        9U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x20U,0x42U, 0x42U, 0x43U, 0x20U, 0x46U, 0x4fU, 0x55U, 0x52U,
        }/*tString[4]*/
    },

    {
        0U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
        ""/*tString[5]*/
    },

    {
        43U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x6fU,
        }/*tString[6]*/
    },
    {
        44U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x05U, 0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U,
            0x63U, 0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU,
            0x20U, 0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU,
            0x70U, 0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U,
            0x20U, 0x64U, 0x6fU, 0x67U,
        }/*tString[7]*/

    },
    {
        8U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x06U, 0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U,
        }/*tString[8]*/

    },
    {
        8U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x10U, 0x00U, 0x0aU, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U,
        }/*tString[9]*/

    },

    {
        8U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x10U, 0x00U, 0x16U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U,
        }/*tString[10]*/
    },
    {
        50U,
        (uint8_t)SYSTEMSTRING_ENCODING_DVB,
        {
            0x05U, 0x74U, 0x68U, 0x65U, 0x86U, 0x20U, 0x71U, 0x75U, 0x69U,
            0x63U, 0x6bU, 0x20U, 0x62U, 0x87U, 0x72U, 0x6fU, 0x77U, 0x6eU,
            0x20U, 0x66U, 0x6fU, 0x78U, 0x20U, 0x86U, 0x6aU, 0x75U, 0x6dU,
            0x70U, 0x73U, 0x20U, 0x6fU, 0x76U, 0x87U, 0x65U, 0x72U, 0x20U,
            0x74U, 0x68U, 0x65U, 0x20U, 0x6cU, 0x86U, 0x87U, 0x61U, 0x7aU,
            0x79U, 0x20U, 0x64U, 0x6fU, 0x67U,
        }/*tString[11]*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_5,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[12]*/

    },
    {
        146U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_6,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA4U,0xACU,0xADU,0xBBU,0xBFU,0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,
            0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,
        }/*tString[13]*/
    },
    {
        20U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_6937_DVB,
        {
            0x86U,0x50U,0x52U,0x41U,0x56U,0x45U,0x45U,0x4eU,0x20U,0x4bU,
            0x55U,0x4dU,0x41U,0x52U,0x87U,0xc1U,0x61U,0xc3U,0x62U,0x63U,
        }/*tString[14]*/
    },
    {
        185U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_7,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA6U,0xA7U,0xA8U,0xA9U,0xABU,0xACU,0xADU,0xAFU,0xB0U,0xB1U,0xB2U,0xB3U,0xB4U,
            0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,0xC1U,0xC2U,0xC3U,0xC4U,
            0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,0xD1U,0xD3U,0xD4U,
            0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,0xE1U,0xE2U,0xE3U,0xE4U,
            0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,0xF1U,0xF2U,0xF3U,0xF4U,
            0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,
        }/*tString[15]*/
    },
    {
        153U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_8,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,
        }/*tString[16]*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_9,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[17]*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_10,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[18]*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_14,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[19]*/
    },
    {
		 50U,
         (uint8_t)SYSTEMSTRING_ENCODING_DVB,
         {
            0x05U, 0x74U, 0x68U, 0x65U, 0x86U, 0x20U, 0x71U, 0x75U,
			0x69U, 0x63U, 0x6bU, 0x80U, 0x20U, 0x62U, 0x87U, 0x72U,
			0x6fU, 0x77U, 0x6eU, 0x20U, 0x66U, 0x87U, 0x86U, 0x20U,
			0x86U, 0x6aU, 0x75U, 0x6dU, 0x86U, 0x73U, 0x20U, 0x93U,
			0x6fU, 0x76U, 0x87U, 0x65U, 0x72U, 0x20U, 0x74U, 0x87U,
			0x20U, 0x6cU, 0x86U, 0x87U, 0x61U, 0x7aU, 0x79U, 0x20U,
			0x64U, 0x6fU,
         }/*tString[20]*/
    },
    {
		92U,
        (uint8_t)SYSTEMSTRING_ENCODING_UTF8_10646_1,
        {
			0xc2U,	0x86U,	0xc2U,  0x82U,  0x81U,	0xd0U,	0x82U,	0xd0U,
            0xc2U,  0x87U,  0x84U,	0xd0U,	0x85U,	0xd0U,	0x86U,	0xd0U,
            0x87U,	0xd0U,	0x88U,	0xd0U,	0x89U,	0xd0U,	0x8aU,	0xd0U,
            0x8bU,	0xd0U,	0x8cU,	0xc2U,	0x86U,	0xd0U,	0x8eU,	0xc2U,
            0x9FU,  0xd0U,	0x8fU,	0xd0U,	0x90U,	0xc2U,	0x87U,	0xd0U,
            0x92U,	0xd0U,	0x93U,	0xd0U,	0x94U,	0xd0U,	0x95U,	0xd0U,
            0x96U,	0xd0U,	0x97U,	0xd0U,	0x98U,	0xd0U,	0x99U,	0xd0U,
            0x9aU,	0xd0U,	0x9bU,	0xd0U,	0x9cU,	0xd0U,	0x9dU,	0xd0U,
            0x9eU,	0xd0U,	0x9fU,	0xd0U,	0xa0U,	0xd0U,	0xa1U,	0xd0U,
            0xa2U,	0xd0U,	0xa3U,	0xd0U,	0xa4U,	0xd0U,	0xa5U,	0xd0U,
            0xa6U,	0xd0U,	0xa7U,	0xd0U,	0xa8U,	0xd0U,	0xa9U,	0xd0U,
            0xaaU,	0xd0U,	0xabU,	0xd0U,
        }/*tString[21]*/
    },
    {
		92U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_10646_1,
        {
			0xe0U,	0x86U,	0x81U,	0xd0U,	0xe0U,  0x9cU,  0x82U,	0xd0U,
            0xe0U,  0x87U,  0x84U,	0xd0U,	0x85U,	0xd0U,	0x86U,	0xd0U,
            0x87U,	0xd0U,	0x88U,	0xd0U,	0x89U,	0xd0U,	0x8aU,	0xd0U,
            0x8bU,	0xd0U,	0x8cU,	0xe0U,	0x86U,	0xe0U,  0x80U,  0xd0U,
            0x8eU,	0xd0U,	0x8fU,	0xd0U,	0x90U,	0xe0U,	0x87U,	0xd0U,
            0x92U,	0xd0U,	0x93U,	0xd0U,	0x94U,	0xd0U,	0x95U,	0xd0U,
            0x96U,	0xd0U,	0x97U,	0xd0U,	0x98U,	0xd0U,	0x99U,	0xd0U,
            0x9aU,	0xd0U,	0x9bU,	0xd0U,	0x9cU,	0xd0U,	0x9dU,	0xd0U,
            0x9eU,	0xd0U,	0x9fU,	0xd0U,	0xa0U,	0xd0U,	0xa1U,	0xd0U,
            0xa2U,	0xd0U,	0xa3U,	0xd0U,	0xa4U,	0xd0U,	0xa5U,	0xd0U,
            0xa6U,	0xd0U,	0xa7U,	0xd0U,	0xa8U,	0xd0U,	0xa9U,	0xd0U,
            0xaaU,	0xd0U,	0xabU,	0xd0U,
        }/*tString[22]*/
    },
    {
        183U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_11,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDFU,0xE0U,0xE1U,0xE2U,0xE3U,0xE4U,
            0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,0xF1U,0xF2U,0xF3U,0xF4U,
            0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,
        }/*tString[23]*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_13,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[24]*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_15,
        {
            0x20U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[25]*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_15,
        {
            0x25U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[26]:added for test cases to cover code*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_15,
        {
            0x40U,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[27]:added for test cases to cover code*/
    },
    {
        191U,
        (uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_15,
        {
            0xCAU,0x21U,0x22U,0x23U,0x24U,0x25U,0x26U,0x27U,0x28U,0x29U,0x2AU,0x2BU,0x2CU,0x2DU,0x2EU,0x2FU,
            0x30U,0x31U,0x32U,0x33U,0x34U,0x35U,0x36U,0x37U,0x38U,0x39U,0x3AU,0x3BU,0x3CU,0x3DU,0x3EU,0x3FU,
            0x40U,0x41U,0x42U,0x43U,0x44U,0x45U,0x46U,0x47U,0x48U,0x49U,0x4AU,0x4BU,0x4CU,0x4DU,0x4EU,0x4FU,
            0x50U,0x51U,0x52U,0x53U,0x54U,0x55U,0x56U,0x57U,0x58U,0x59U,0x5AU,0x5BU,0x5CU,0x5DU,0x5EU,0x5FU,
            0x60U,0x61U,0x62U,0x63U,0x64U,0x65U,0x66U,0x67U,0x68U,0x69U,0x6AU,0x6BU,0x6CU,0x6DU,0x6EU,0x6FU,
            0x70U,0x71U,0x72U,0x73U,0x74U,0x75U,0x76U,0x77U,0x78U,0x79U,0x7AU,0x7BU,0x7CU,0x7DU,0x7EU,0xA0U,
            0xA1U,0xA2U,0xA3U,0xA4U,0xA5U,0xA6U,0xA7U,0xA8U,0xA9U,0xAAU,0xABU,0xACU,0xADU,0xAEU,0xAFU,0xB0U,
            0xB1U,0xB2U,0xB3U,0xB4U,0xB5U,0xB6U,0xB7U,0xB8U,0xB9U,0xBAU,0xBBU,0xBCU,0xBDU,0xBEU,0xBFU,0xC0U,
            0xC1U,0xC2U,0xC3U,0xC4U,0xC5U,0xC6U,0xC7U,0xC8U,0xC9U,0xCAU,0xCBU,0xCCU,0xCDU,0xCEU,0xCFU,0xD0U,
            0xD1U,0xD2U,0xD3U,0xD4U,0xD5U,0xD6U,0xD7U,0xD8U,0xD9U,0xDAU,0xDBU,0xDCU,0xDDU,0xDEU,0xDFU,0xE0U,
            0xE1U,0xE2U,0xE3U,0xE4U,0xE5U,0xE6U,0xE7U,0xE8U,0xE9U,0xEAU,0xEBU,0xECU,0xEDU,0xEEU,0xEFU,0xF0U,
            0xF1U,0xF2U,0xF3U,0xF4U,0xF5U,0xF6U,0xF7U,0xF8U,0xF9U,0xFAU,0xFBU,0xFCU,0xFDU,0xFEU,0xFFU,
        }/*tString[28]:added for test cases to cover code*/
    },
	{
		14U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16,
		{
			0xFEU,0xFFU,0x00U,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,
		}/*tString[29] UTF16 Type-BE with bom count*/
	},
	{
		14U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16,
		{
			0xFFU,0xFEU,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,0x00U
		}/*tString[30] UTF16 Type-LE with bom count*/
	},
	{
		14U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16_BE,
		{
			0xFEU,0xFFU,0x00U,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,
		}/*tString[31] UTF16BE with bom count*/
	},
	{
		14U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16_LE,
		{
			0xFFU,0xFEU,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,0x00U,
		}/*tString[32] UTF16LE With Bom Count*/
	},
	{
		12U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16,
		{
			0x00U,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,
		}/*tString[33] UTF16 default(BE) without Bom count*/
	},
	{
		12U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16_BE,
		{
			0x00U,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,
		}/*tString[34] UTF16BE without Bom count*/
	},
	{
		12U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16_LE,
		{
			0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,0x00U,
		}/*tString[35] UTF16LE Without Bom count*/
	},
	{
		6U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x4EU,0x69U,0x6BU,0x68U,0x69U,0x6CU,
		}/*tString[36] UTF8 (required result)*/
	},
	{
		10U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16_BE,
		{
			0xF2U,0xE8U,0xE7U,0xF9U,0xE0U,0x31U,0x32U,0x33U,0x34U,0x35U,
		}/*tString[37] UTF16LE Without Bom count*/
	},
	{
		12U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16_LE,
		{
			0x6CU,0x4EU,0x69U,0x69U,0x54U,0x68U,0x43U,0x6BU,0x69U,0x69U,0x4EU,0x6CU,
		}/*tString[38] UTF16LE Without Bom count*/
	},
	{
		15U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0xEFU,0x8BU,0xA8U,0xEEU,0x9FU,0xB9U,0xEEU,0x80U,0xB1U,0xE3U,0x88U,0xB3U,0xE3U,0x90U,
			0xB5U,
		}/*tString[39] UTF8 O/P--tstring[37][38]*/
	},
	{
		15U,
		(uint8_t)SYSTEMSTRING_ENCODING_DVB,
		{
			0x11U,0xFEU,0xFFU,0x00U,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,
		}/*tString[40] DVB(ISO_10646_1) with bom count*/
	},
	{
		13U,
		(uint8_t)SYSTEMSTRING_ENCODING_DVB,
		{
			0x11U,0x00U,0x4EU,0x00U,0x69U,0x00U,0x6BU,0x00U,0x68U,0x00U,0x69U,0x00U,0x6CU,
		}/*tString[41] DVB(ISO_10646_1) without bom count*/
	},
	{
		6U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x4EU,0x69U,0x6BU,0x68U,0x69U,0x6CU,
		}/*tString[42] UTF8 (required result)*/
	},

     /*test bytes for Compare functionality*/
    {
        43U,
        (uint8_t)SYSTEMSTRING_ENCODING_UTF8,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
        }/*tString[43]*/
    },
    /*Bytes which is greater than tString[29]*/
    {
        43U,
        (uint8_t)SYSTEMSTRING_ENCODING_UTF8,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x75U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U,
        }/*tString[44]*/
    },
    /*Bytes which length is greater than tString[29]*/
    {
        45U,
        (uint8_t)SYSTEMSTRING_ENCODING_UTF8,
        {
            0x74U, 0x68U, 0x65U, 0x20U, 0x71U, 0x75U, 0x69U, 0x63U,
            0x6bU, 0x20U, 0x62U, 0x72U, 0x6fU, 0x77U, 0x6eU, 0x20U,
            0x66U, 0x6fU, 0x78U, 0x20U, 0x6aU, 0x75U, 0x6dU, 0x70U,
            0x73U, 0x20U, 0x6fU, 0x76U, 0x65U, 0x72U, 0x20U, 0x74U,
            0x68U, 0x65U, 0x20U, 0x6cU, 0x61U, 0x7aU, 0x79U, 0x20U,
            0x64U, 0x6fU, 0x67U, 0x65U,0x66U,
        }/*tString[45]*/
    },
	{
		13U,
		(uint8_t)SYSTEMSTRING_ENCODING_ASCII,
		{
			0x53U,0x79U,0x73U,0x74U,0x65U,0x6DU,0x20U,0x73U,0x74U,0x72U,0x69U,0x6EU,
			0x67U,
		}/*tString[46]:added for base64 testing. String <System string> in ASCII*/
	},
	{
		20U,
		(uint8_t)SYSTEMSTRING_ENCODING_BASE64,
		{
			0x55U,0x33U,0x6CU,0x7AU,0x64U,0x47U,0x56U,0x74U,0x49U,0x48U,0x4EU,0x30U,
			0x63U,0x6DU,0x6CU,0x75U,0x5AU,0x77U,0x3DU,0x3DU
		}/*tString[47]:added for base64 testing. Encoded form of <System string> in base64*/
	},
	{
		8U,
		(uint8_t)SYSTEMSTRING_ENCODING_ASCII,
		{
			0x46U,0x75U,0x73U,0x69U,0x6FU,0x6EU,0x4DU,0x57U
		}/*tString[48]:added for base64 testing. Encoded form of <FusionMW> in base64*/
	},
	{
		12U,
		(uint8_t)SYSTEMSTRING_ENCODING_BASE64,
		{
			0x52U,0x6EU,0x56U,0x7AU,0x61U,0x57U,0x39U,0x75U,0x54U,0x56U,0x63U,0x3DU
		}/*tString[49]:added for base64 testing. Encoded form of <FusionMW> in base64*/
	},
	{
		12U,
		(uint8_t)SYSTEMSTRING_ENCODING_ASCII,
		{
			0x53U,0x79U,0x73U,0x74U,0x65U,0x6DU,0x73U,0x74U,0x72U,0x69U,0x6EU,0x67U
		}/*tString[50]:added for base64 testing. Encoded form of <Systemstring> in base64*/
	},
	{
		16U,
		(uint8_t)SYSTEMSTRING_ENCODING_BASE64,
		{
			0x55U,0x33U,0x6CU,0x7AU,0x64U,0x47U,0x56U,0x74U,0x63U,0x33U,0x52U,0x79U,
			0x61U,0x57U,0x35U,0x6EU
		}/*tString[51]:added for base64 testing. Encoded form of <Systemstring> in base64*/
	},
	{
		26U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x58U,	0x59U,	0x5aU,	0x5bU,	0x5cU,	0x5dU,	0x5eU,	0x5fU,
			0x60U,	0x61U,	0x62U,	0x63U,	0x64U,	0x65U,	0x66U,	0x67U,
			0xe2U,	0x86U,	0x90U,	0xe2U,	0x86U,	0x93U,	0xccU,	0x81U,
			0xcbU,	0x89U,
		}
		/*tString[52]*/
	},
	{
		236U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x50U,	0x51U,	0x52U,	0x53U,	0x54U,	0x55U,	0x56U,	0x57U,
			0x58U,	0x59U,	0x5aU,	0x5bU,	0x5cU,	0x5dU,	0x5eU,	0x5fU,
			0x60U,	0x61U,	0x62U,	0x63U,	0x64U,	0x65U,	0x66U,	0x67U,
			0x68U,	0x69U,	0x6aU,	0x6bU,	0x6cU,	0x6dU,	0x6eU,	0x6fU,
			0x70U,	0x71U,	0x72U,	0x73U,	0x74U,	0x75U,	0x76U,	0x77U,
			0x78U,	0x79U,	0x7aU,	0x7bU,	0x7cU,	0x7dU,	0x7eU,	0xc2U,

			0xa0U,	0xd0U,	0x81U,	0xd0U,	0x82U,	0xd0U,	0x83U,	0xd0U,
			0x84U,	0xd0U,	0x85U,	0xd0U,	0x86U,	0xd0U,	0x87U,	0xd0U,
			0x88U,	0xd0U,	0x89U,	0xd0U,	0x8bU,	0xd0U,
			0x8cU,	0xc2U,	0xadU,	0xd0U,	0x8eU,	0xd0U,	0x8fU,	0xd0U,
			0x90U,	0xd0U,	0x91U,	0xd0U,	0x92U,	0xd0U,	0x93U,	0xd0U,
			0x94U,	0xd0U,	0x95U,	0xd0U,	0x96U,	0xd0U,	0x97U,	0xd0U,
			0x98U,	0xd0U,	0x99U,	0xd0U,	0x9aU,	0xd0U,	0x9bU,	0xd0U,
			0x9cU,	0xd0U,	0x9dU,	0xd0U,	0x9eU,	0xd0U,	0x9fU,	0xd0U,
			0xa0U,	0xd0U,	0xa1U,	0xd0U,	0xa2U,	0xd0U,	0xa3U,	0xd0U,
			0xa4U,	0xd0U,	0xa5U,	0xd0U,	0xa6U,	0xd0U,	0xa7U,	0xd0U,
			0xa8U,	0xd0U,	0xa9U,	0xd0U,	0xaaU,	0xd0U,	0xabU,	0xd0U,
			0xacU,	0xd0U,	0xadU,	0xd0U,	0xaeU,	0xd0U,	0xafU,	0xd0U,
			0xb0U,	0xd0U,	0xb1U,	0xd0U,	0xb2U,	0xd0U,	0xb3U,	0xd0U,
			0xb4U,	0xd0U,	0xb5U,	0xd0U,	0xb6U,	0xd0U,	0xb7U,	0xd0U,
			0xb8U,	0xd0U,	0xb9U,	0xd0U,	0xbaU,	0xd0U,	0xbbU,	0xd0U,
			0xbcU,	0xd0U,	0xbdU,	0xd0U,	0xbeU,	0xd0U,	0xbfU,	0xd1U,
			0x80U,	0xd1U,	0x81U,	0xd1U,	0x82U,	0xd1U,	0x83U,	0xd1U,
			0x84U,	0xd1U,	0x85U,	0xd1U,	0x86U,	0xd1U,	0x87U,	0xd1U,
			0x88U,	0xd1U,	0x89U,	0xd1U,	0x8bU,	0xd1U,
			0x8cU,	0xd1U,	0x8dU,	0xd1U,	0x8eU,	0xd1U,	0x8fU,	0xe2U,
			0x84U,	0x96U,	0xd1U,	0x91U,	0xd1U,	0x92U,	0xd1U,	0x93U,
			0xd1U,	0x94U,	0xd1U,	0x95U,	0xd1U,	0x96U,	0xd1U,	0x97U,
			0xd1U,	0x98U,	0xd1U,	0x99U,	0xd1U,	0x9aU,	0xd1U,	0x9bU,
			0xd1U,	0x9cU,	0xc2U,	0xa7U,	0xd1U,	0x9eU,	0xd1U,	0x9fU,
		}/*tString[53]*/

	},
	{
		146U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x50U,	0x51U,	0x52U,	0x53U,	0x54U,	0x55U,	0x56U,	0x57U,
			0x58U,	0x59U,	0x5aU,	0x5bU,	0x5cU,	0x5dU,	0x5eU,	0x5fU,
			0x60U,	0x61U,	0x62U,	0x63U,	0x64U,	0x65U,	0x66U,	0x67U,
			0x68U,	0x69U,	0x6aU,	0x6bU,	0x6cU,	0x6dU,	0x6eU,	0x6fU,
			0x70U,	0x71U,	0x72U,	0x73U,	0x74U,	0x75U,	0x76U,	0x77U,
			0x78U,	0x79U,	0x7aU,	0x7bU,	0x7cU,	0x7dU,	0x7eU,	0xc2U,

			0xa0U,	0xc2U,	0xa4U,	0xd8U, 	0x8cU,	0xc2U,	0xadU,	0xd8U,
			0x9bU,	0xd8U,	0x9fU,	0xd8U,	0xa1U,	0xd8U,	0xa2U,	0xd8U,
			0xa3U,	0xd8U,	0xa4U,	0xd8U,	0xa5U,	0xd8U,	0xa6U,	0xd8U,
			0xa7U,	0xd8U,	0xa8U,	0xd8U,	0xa9U,	0xd8U,	0xaaU,	0xd8U,
			0xabU,	0xd8U,	0xacU,	0xd8U,	0xadU,	0xd8U,	0xaeU,	0xd8U,
			0xafU,	0xd8U,	0xb0U,	0xd8U,	0xb1U,	0xd8U,	0xb2U,	0xd8U,
			0xb3U,	0xd8U,	0xb4U,	0xd8U,	0xb5U,	0xd8U,	0xb6U,	0xd8U,
			0xb7U,	0xd8U,	0xb8U,	0xd8U,	0xb9U,	0xd8U,	0xbaU,	0xd9U,
			0x80U,	0xd9U,	0x81U,	0xd9U,	0x82U,	0xd9U,	0x83U,	0xd9U,
			0x84U,	0xd9U,	0x85U,	0xd9U,	0x86U,	0xd9U,	0x87U,	0xd9U,
			0x88U,	0xd9U,	0x89U,	0xd9U,	0x8bU,	0xd9U,
			0x8cU,	0xd9U,	0x8dU,	0xd9U,	0x8eU,	0xd9U,	0x8fU,	0xd9U,
			0x90U,	0xd9U,	0x91U, 	0x24U,
		}/*tString[54]*/
	},
	{
		162U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x50U,	0x51U,	0x52U,	0x53U,	0x54U,	0x55U,	0x56U,	0x57U,
			0x58U,	0x59U,	0x5aU,	0x5bU,	0x5cU,	0x5dU,	0x5eU,	0x5fU,
			0x60U,	0x61U,	0x62U,	0x63U,	0x64U,	0x65U,	0x66U,	0x67U,
			0x68U,	0x69U,	0x6aU,	0x6bU,	0x6cU,	0x6dU,	0x6eU,	0x6fU,
			0x70U,	0x71U,	0x72U,	0x73U,	0x74U,	0x75U,	0x76U,	0x77U,
			0x78U,	0x79U,	0x7aU,	0x7bU,	0x7cU,	0x7dU,	0x7eU,	0xc2U,

			0xa0U,	0xc2U,	0xa2U,	0xc2U,	0xa3U,	0xc2U,	0xa4U,	0xc2U,
			0xa5U,	0xc2U,	0xa6U,	0xc2U,	0xa7U,	0xc2U,	0xa8U,	0xc2U,
			0xa9U,	0xc3U,	0x97U,	0xc2U,	0xabU,	0xc2U,	0xacU,	0xc2U,
			0xadU,	0xc2U,	0xaeU,	0xc2U,	0xb0U,	0xc2U,
			0xb1U,	0xc2U,	0xb2U,	0xc2U,	0xb3U,	0xc2U,	0xb4U,	0xc2U,
			0xb5U,	0xc2U,	0xb6U,	0xc2U,	0xb7U,	0xc2U,	0xb8U,	0xc2U,
			0xb9U,	0xc3U,	0xb7U,	0xc2U,	0xbbU,	0xc2U,	0xbcU,	0xc2U,
			0xbdU,	0xc2U,	0xbeU,	0xe2U,	0x80U,	0x97U,	0xd7U,	0x90U,
			0xd7U,	0x91U,	0xd7U,	0x92U,	0xd7U,	0x93U,	0xd7U,	0x94U,
			0xd7U,	0x95U,	0xd7U,	0x96U,	0xd7U,	0x97U,	0xd7U,	0x98U,
			0xd7U,	0x99U,	0xd7U,	0x9aU,	0xd7U,	0x9bU,	0xd7U,	0x9cU,
			0xd7U,	0x9dU,	0xd7U,	0x9eU,	0xd7U,	0x9fU,	0xd7U,	0xa0U,
			0xd7U,	0xa1U,	0xd7U,	0xa2U,	0xd7U,	0xa3U,	0xd7U,	0xa4U,
			0xd7U,	0xa5U,	0xd7U,	0xa6U,	0xd7U,	0xa7U,	0xd7U,	0xa8U,
			0xd7U,	0xa9U,	0xd7U,	0xaaU,
		}/*tString[55]*/
	},
	{
		237U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x50U,	0x51U,	0x52U,	0x53U,	0x54U,	0x55U,	0x56U,	0x57U,
			0x58U,	0x59U,	0x5aU,	0x5bU,	0x5cU,	0x5dU,	0x5eU,	0x5fU,
			0x60U,	0x61U,	0x62U,	0x63U,	0x64U,	0x65U,	0x66U,	0x67U,
			0x68U,	0x69U,	0x6aU,	0x6bU,	0x6cU,	0x6dU,	0x6eU,	0x6fU,
			0x70U,	0x71U,	0x72U,	0x73U,	0x74U,	0x75U,	0x76U,	0x77U,
			0x78U,	0x79U,	0x7aU,	0x7bU,	0x7cU,	0x7dU,	0x7eU,	0xc2U,

			0xa0U,	0xc2U,	0xa1U,	0xc2U,	0xa2U,	0xc2U,	0xa3U,	0xc2U,
			0xa4U,	0xc2U,	0xa5U,	0xc2U,	0xa6U,	0xc2U,	0xa7U,	0xc2U,
			0xa8U,	0xc2U,	0xa9U,	0xc2U,	0xaaU,	0xc2U,	0xabU,	0xc2U,
			0xacU,	0xc2U,	0xadU,	0xc2U,	0xaeU,	0xc2U,	0xafU,	0xc2U,
			0xb0U,	0xc2U,	0xb1U,	0xc2U,	0xb2U,	0xc2U,	0xb3U,	0xc2U,
			0xb4U,	0xc2U,	0xb5U,	0xc2U,	0xb6U,	0xc2U,	0xb7U,	0xc2U,
			0xb8U,	0xc2U,	0xb9U,	0xc2U,	0xbaU,	0xc2U,	0xbbU,	0xc2U,
			0xbcU,	0xc2U,	0xbdU,	0xc2U,	0xbeU,	0xc2U,	0xbfU,	0xc3U,
			0x80U,	0xc3U,	0x81U,	0xc3U,	0x82U,	0xc3U,	0x83U,	0xc3U,
			0x84U,	0xc3U,	0x85U,	0xc3U,	0x86U,	0xc3U,	0x87U,	0xc3U,
			0x88U,	0xc3U,	0x89U,	0xc3U,	0x8bU,	0xc3U,
			0x8cU,	0xc3U,	0x8dU,	0xc3U,	0x8eU,	0xc3U,	0x8fU,	0xc4U,
			0x9eU,	0xc3U,	0x91U,	0xc3U,	0x92U,	0xc3U,	0x93U,	0xc3U,
			0x94U,	0xc3U,	0x95U,	0xc3U,	0x96U,	0xc3U,	0x97U,	0xc3U,
			0x98U,	0xc3U,	0x99U,	0xc3U,	0x9aU,	0xc3U,	0x9bU,	0xc3U,
			0x9cU,	0xc4U,	0xb0U,	0xc5U,	0x9eU,	0xc3U,	0x9fU,	0xc3U,
			0xa0U,	0xc3U,	0xa1U,	0xc3U,	0xa2U,	0xc3U,	0xa3U,	0xc3U,
			0xa4U,	0xc3U,	0xa5U,	0xc3U,	0xa6U,	0xc3U,	0xa7U,	0xc3U,
			0xa8U,	0xc3U,	0xa9U,	0xc3U,	0xaaU,	0xc3U,	0xabU,	0xc3U,
			0xacU,	0xc3U,	0xadU,	0xc3U,	0xaeU,	0xc3U,	0xafU,	0xc4U,
			0x9fU,	0xc3U,	0xb1U,	0xc3U,	0xb2U,	0xc3U,	0xb3U,	0xc3U,
			0xb4U,	0xc3U,	0xb5U,	0xc3U,	0xb6U,	0xc3U,	0xb7U,	0xc3U,
			0xb8U,	0xc3U,	0xb9U,	0xc3U,	0xbaU,	0xc3U,	0xbbU,	0xc3U,
			0xbcU,	0xc4U,	0xb1U,	0xc5U,	0x9fU,	0xc3U,	0xbfU,
		}/*tString[56]*/
	},
	{
		32U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x58U,	0x59U,	0x5aU,	0x5bU,	0x5cU,	0x5dU,	0x5eU,	0x5fU,
			0x60U,	0x61U,	0x62U,	0x63U,	0x64U,	0x65U,	0x66U,	0x67U,

			0xc4U,	0x84U,	0xc4U,	0xbbU,	0xc5U,	0xa0U,	0xc4U,	0xa9U,
			0xc3U,	0x8dU,	0xc3U,	0x98U,	0xc4U,	0x81U,	0xc3U,	0xb5U,
		}/*tString[57]*/
	},
	{
		128U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF16,
		{
			 0x00U,0x50U,0x00U, 0x51U,0x00U, 0x52U,0x00U, 0x53U,0x00U, 0x54U,0x00U, 0x55U,0x00U, 0x56U,0x00U, 0x57U,
			 0x00U,0x58U,0x00U, 0x59U,0x00U, 0x5aU,0x00U, 0x5bU,0x00U, 0x5cU,0x00U, 0x5dU,0x00U, 0x5eU,0x00U, 0x5fU,
			 0x00U,0x60U,0x00U, 0x61U,0x00U, 0x62U,0x00U, 0x63U,0x00U, 0x64U,0x00U, 0x65U,0x00U, 0x66U,0x00U, 0x67U,
			 0x00U,0x68U,0x00U, 0x69U,0x00U, 0x6aU,0x00U, 0x6bU,0x00U, 0x6cU,0x00U, 0x6dU,0x00U, 0x6eU,0x00U, 0x6fU,
			 0x00U,0x70U,0x00U, 0x71U,0x00U, 0x72U,0x00U, 0x73U,0x00U, 0x74U,0x00U, 0x75U,0x00U, 0x76U,0x00U, 0x77U,
			 0x00U,0x78U,0x00U, 0x79U,0x00U, 0x7aU,0x00U, 0x7bU,0x00U, 0x7cU,0x00U, 0x7dU,0x00U, 0x7eU,0x00U, 0xa0U,

		 	 0x00U,0xa4U, 0x06U,0x0cU, 0x00U,0xadU, 0x06U,0x1bU, 0x06U,0x1fU,0x06U, 0x21U,0x06U, 0x22U, 0x06U,0x23U,
			 0x06U,0x24U,0x06U, 0x25U,0x06U, 0x26U,0x06U, 0x27U,0x06U, 0x28U,0x06U, 0x29U,0x06U, 0x2aU,0x06U, 0x2bU,
		}/*tString[58]*/
	},
	{
		10U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x79U,	0x7aU,	0x7bU,	0x7cU,	0x7dU,	0x7fU,	0xc2U,
			0xa0U,	0xc2U,	0xa2U,
		}/*tString[59]*/
	},
	{
		11U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x4EU,0x69U,0x6BU,0x68U,0x69U,0xC2U,0xB3U,0x6CU,0xCBU,0x99U,0x40U
		}/*tString[60]:added for UTF8 to Latin1 testing, with invalid 2 byte character */
	},
	{
		12U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x4EU,0x69U,0x6BU,0x68U,0x69U,0xC2U,0xB3U,0x6CU,0xE2U,0x82U,0xACU,0x42U
		}/*tString[61]:added for UTF8 to Latin1 testing, with invalid 3 byte character */
	},
	{
		18U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x6CU,0x27U,0xC3U,0xA9U,0x6CU,0xC3U,0xA8U,0x76U,0x65U,0x20U,0x73U,0x65U,
			0x20U,0x6CU,0xC3U,0xA8U,0x76U, 0x65U
		}/*tString[62]:added for UTF8 to Latin1 testing, with valid UTF8 characters(l'Ã©lÃ¨ve se lÃ¨ve)*/
	},
	{
		15U,
		(uint8_t)SYSTEMSTRING_ENCODING_ISO_8859_1,
		{
			0x6CU,0x27U,0xE9U,0x6CU,0xE8U,0x76U,0x65U,0x20U,0x73U,0x65U,0x20U,0x6CU,
			0xE8U,0x76U,0x65U
		}/*tString[63]:added for UTF8 to Latin1 testing, with valid Latin1 characters(l'élève se lève)*/
	},
	{
		8U,
		(uint8_t)SYSTEMSTRING_ENCODING_DVB,
		{
			0x5AU,0x65U,0x65U,0x20U,0x43U,0x61U,0x66U,0xE9U
		}/*tString[64]:valid characters(Zee Café)*/
	},
	{
		9U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x5AU,0x65U,0x65U,0x20U,0x43U,0x61U,0x66U,0xC3U,0xA9U
		}/*tString[65]:valid characters in UTF8(Zee Café)*/
	},
	{
		10U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x5AU,0x65U,0x65U,0x20U,0x43U,0x61U,0x66U,0x65U,0x80U,0x87U
		}/*tString[66]:valid characters in UTF8(Zee Cafe) and 0x80 and 0x87 for out of ASCII range*/
	},
	{
		10U,
		(uint8_t)SYSTEMSTRING_ENCODING_UTF8,
		{
			0x5AU,0x45U,0x45U,0x20U,0x43U,0x41U,0x46U,0x45U,0x80U,0x87U
		}/*tString[67]:expected bytes after converting to Upper*/
	}
};


const int32_t tStringSize = (int32_t)(sizeof(tString) / sizeof (testString));

SYSTEMSTRING_Handle tHandle[sizeof(tString) / sizeof (testString)];
SYSTEMSTRING_Handle tClone[sizeof(tString) / sizeof (testString)];
SYSTEMLANG_ISO639 tLanguage[sizeof(tString) / sizeof (testString)];


extern uint16_t SYSTEMSTRING_UTF8toUCS(uint32_t *punc,const uint8_t *str,uint16_t n );
extern bool      SYSTEMSTRING_GetBytesCountUTF8toUCS(const uint8_t *pstr,uint16_t *byteLen);
extern uint16_t SYSTEMSTRING_iso8859_1_touni( uint32_t *punc,const uint8_t *str,uint16_t n );
extern uint16_t SYSTEMSTRING_iso8859_2_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
extern uint16_t SYSTEMSTRING_iso8859_3_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
extern uint16_t SYSTEMSTRING_iso8859_4_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
extern uint16_t SYSTEMSTRING_ksc5601_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
extern uint16_t SYSTEMSTRING_big5_touni (uint32_t *punc,const uint8_t *str,uint16_t n);
extern uint16_t SYSTEMSTRING_gb2312_touni(uint32_t *punc,const uint8_t *str,uint16_t n);






void testStringWithsingleControlChar(void);
void testSYSTEMSTRING_GetVersionString(void);
void testCreateWrongParam(void);
void testCreate(void);
void testClone(void);
void testCloneNonClonable(void);
void testGetBytes(void);
void testSerialize(void);
void testEquals(void);
void testCompare(void);
void testGetCharacterAt(void);
void testCharacterCompare(void);
#if 0
void CheckMemory(void);
#endif
int  initSystemstringSuite(void);
int  termSystemstringSuite(void);
CU_ErrorCode addSystemstringTests(CU_pSuite pSuite);
void testEmphasized(void);
void testNULLHandle(void);
void testCodeCoverage(void);
void testLocalFunctions(void);
void testToUpper(void);





/**
 * @brief testCreateWrongParam
  *
  *
  *  @if REQPRO
  *  \li \b TEST 1.1
  *  \li \b REQUIREMENTS 193326
  *  @endif
  *
 */
void testCreateWrongParam(void)
{
    SYSTEM_STATUS error;

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length,(SYSTEMSTRING_Encoding)-1, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

     error = SYSTEMSTRING_Create(NULL, 0U, (SYSTEMSTRING_Encoding)-1, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length,(SYSTEMSTRING_Encoding)-1, tLanguage[0], true, NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, SYSTEMSTRING_ENCODING_UNCHANGED,tLanguage[0],true,&tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_Create(tString[10].bytes, tString[10].length, SYSTEMSTRING_ENCODING_DVB, tLanguage[0], true, &tHandle[10]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_ENCODING_UNKNOWN);

}

/**
 * @brief testCreate
  *
  *
  *  @if REQPRO
  *  \li \b TEST 1.2
  *  \li \b REQUIREMENTS 193322 193323 193324 193325 193326 193327 193331 193332 193333 193334 193335
  *  @endif
  *
 */
void testCreate(void)
{
    SYSTEM_STATUS error;
    uint32_t result;
    SYSTEMLANG_ISO639 language;
    bool equal;
    uint32_t byteLength;
    uint8_t *bufferResult;
    uint32_t actualLength;





    /* Create object */
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check object properties */
    error = SYSTEMSTRING_GetByteLength(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[0].length);

    error = SYSTEMSTRING_GetCharacterLength(tHandle[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[0].length);

    error = SYSTEMSTRING_GetEncoding(tHandle[0], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[0].encoding);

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

    /*****************************************************/
        /* Create object */
    error = SYSTEMSTRING_Create(tString[7].bytes, tString[7].length, (SYSTEMSTRING_Encoding)tString[7].encoding, tLanguage[7], true, &tHandle[7]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check object properties */
    error = SYSTEMSTRING_GetByteLength(tHandle[7], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, (uint32_t)tString[7].length - 1U);

    error = SYSTEMSTRING_GetCharacterLength(tHandle[7], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, (uint32_t)tString[7].length - 1U);

    error = SYSTEMSTRING_GetEncoding(tHandle[7], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_ISO_8859_9);

    error = SYSTEMSTRING_GetLanguage(tHandle[7], &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[7], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMLANG_STATUS_OK);
    CU_ASSERT(equal);

    error = SYSTEMSTRING_IsClonable(tHandle[7], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT(equal);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[7]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /***************Test Encodings Returned**************************/
        /* Create object */
    error = SYSTEMSTRING_Create(tString[8].bytes, tString[8].length, (SYSTEMSTRING_Encoding)tString[8].encoding, tLanguage[8], true, &tHandle[8]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetEncoding(tHandle[8], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_ISO_8859_10);

        /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[8]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Create object */
    error = SYSTEMSTRING_Create(tString[9].bytes, tString[9].length, (SYSTEMSTRING_Encoding)tString[9].encoding, tLanguage[9], true, &tHandle[9]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetEncoding(tHandle[9], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_ISO_8859_10);

            /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[9]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


    /*******************************/
    /* Case of a zero-sized object */
    /*******************************/

    /* Create object */
    error = SYSTEMSTRING_Create(tString[5].bytes, tString[5].length,(SYSTEMSTRING_Encoding)tString[5].encoding, tLanguage[5], true, &tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check object properties */
    error = SYSTEMSTRING_GetByteLength(tHandle[5], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].length);

    error = SYSTEMSTRING_GetCharacterLength(tHandle[5], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].length);

    error = SYSTEMSTRING_GetEncoding(tHandle[5], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].encoding);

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


/* UTF 16 Type - BE (with Bom count)*/
	error = SYSTEMSTRING_Create(tString[29].bytes, tString[29].length, (SYSTEMSTRING_Encoding)tString[29].encoding, tLanguage[29], true, &tHandle[29]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[29], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_BE);
	error = SYSTEMSTRING_GetByteLength(tHandle[29], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[36].length);
	bufferResult = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[29], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[36].bytes, (size_t)actualLength), 0);



		/* Destroy the Systemstring*/
	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[29]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


/*UTF 16 Type - LE (with Bom count)*/
	error = SYSTEMSTRING_Create(tString[30].bytes, tString[30].length, (SYSTEMSTRING_Encoding)tString[30].encoding, tLanguage[30], true, &tHandle[30]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[30], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_LE);
	error = SYSTEMSTRING_GetByteLength(tHandle[30], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[36].length);
	bufferResult = (uint8_t *)MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[30], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[36].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[30]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


/*UTF 16BE (with Bom count)*/
	error = SYSTEMSTRING_Create(tString[31].bytes, tString[31].length, (SYSTEMSTRING_Encoding)tString[31].encoding, tLanguage[31], true, &tHandle[31]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetEncoding(tHandle[31], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_BE);
	error = SYSTEMSTRING_GetByteLength(tHandle[31], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[36].length);
	bufferResult = (uint8_t *)MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[31], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[36].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[31]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);



/*UTF 16LE (with Bom count)*/
	error = SYSTEMSTRING_Create(tString[32].bytes, tString[32].length, (SYSTEMSTRING_Encoding)tString[32].encoding, tLanguage[32], true, &tHandle[32]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[32], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_LE);
	error = SYSTEMSTRING_GetByteLength(tHandle[32], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[36].length);
	bufferResult = (uint8_t *)MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[32], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[36].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[32]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


/*UTF 16 type(default) BE (without Bom count)*/
	error = SYSTEMSTRING_Create(tString[33].bytes, tString[33].length, (SYSTEMSTRING_Encoding)tString[33].encoding, tLanguage[33], true, &tHandle[33]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[33], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_BE);
	error = SYSTEMSTRING_GetByteLength(tHandle[33], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[36].length);
	bufferResult = (uint8_t *)MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[33], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[36].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[33]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


/*UTF 16BE (without Bom count)*/
	error = SYSTEMSTRING_Create(tString[34].bytes, tString[34].length, (SYSTEMSTRING_Encoding)tString[34].encoding, tLanguage[34], true, &tHandle[34]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[34], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_BE);
	error = SYSTEMSTRING_GetByteLength(tHandle[34], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[36].length);
	bufferResult = (uint8_t *)MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[34], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[36].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[34]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


/*UTF 16LE (without Bom count)*/
	error = SYSTEMSTRING_Create(tString[35].bytes, tString[35].length, (SYSTEMSTRING_Encoding)tString[35].encoding, tLanguage[35], true, &tHandle[35]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[35], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_LE);
	error = SYSTEMSTRING_GetByteLength(tHandle[35], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[36].length);
	bufferResult = (uint8_t *)MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[35], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[36].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[35]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


/* UTF 16BE (without Bom count)*/
	error = SYSTEMSTRING_Create(tString[37].bytes, tString[37].length, (SYSTEMSTRING_Encoding)tString[37].encoding, tLanguage[37], true, &tHandle[37]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[37], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_BE);
	error = SYSTEMSTRING_GetByteLength(tHandle[37], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[39].length);
	bufferResult = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[37], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[39].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[37]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


	/* UTF 16 Type - BE (with Bom count)(DVB)*/
	error = SYSTEMSTRING_Create(tString[40].bytes, tString[40].length, (SYSTEMSTRING_Encoding)tString[40].encoding, tLanguage[40], true, &tHandle[40]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	error = SYSTEMSTRING_GetEncoding(tHandle[40], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_BE);
	error = SYSTEMSTRING_GetByteLength(tHandle[40], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[42].length);
	bufferResult = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[40], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[42].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[40]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


	/*UTF 16 BE without Bom count(DVB)*/
	error = SYSTEMSTRING_Create(tString[41].bytes, tString[41].length, (SYSTEMSTRING_Encoding)tString[41].encoding, tLanguage[41], true, &tHandle[41]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetEncoding(tHandle[41], (SYSTEMSTRING_Encoding *) &result);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(result, (uint32_t)SYSTEMSTRING_ENCODING_UTF16_BE);
	error = SYSTEMSTRING_GetByteLength(tHandle[41], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,tString[42].length);
	bufferResult = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferResult);
	error = SYSTEMSTRING_GetBytes(tHandle[41], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferResult);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(memcmp(bufferResult, tString[42].bytes, (size_t)actualLength), 0);

		/* Destroy the Systemstring*/

	error = MEMMAN_API_FreeStatic(bufferResult);
	error = SYSTEMSTRING_Destroy(tHandle[41]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
}

/**
 * @brief testClone
  *
  *
  *  @if REQPRO
  *  \li \b TEST 2.1
  *  \li \b REQUIREMENTS 193324 193325 193328 193330 193331 193332 193333 193334 193335
  *  @endif
  *
 */
void testClone(void)
{
    SYSTEM_STATUS error;
    uint32_t result;
    SYSTEMLANG_ISO639 language;
    bool equal;


    /* Create object */
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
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
    CU_ASSERT_EQUAL(result, tString[0].length);

    error = SYSTEMSTRING_GetCharacterLength(tClone[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[0].length);

    error = SYSTEMSTRING_GetEncoding(tClone[0], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[0].encoding);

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
    error = SYSTEMSTRING_Create(tString[5].bytes, tString[5].length,(SYSTEMSTRING_Encoding) tString[5].encoding, tLanguage[5], true, &tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Clone a clonable object */
    error = SYSTEMSTRING_Clone(tHandle[5], &tClone[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Check that clone has the same properties as source object */
    error = SYSTEMSTRING_GetByteLength(tClone[5], SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].length);

    error = SYSTEMSTRING_GetCharacterLength(tClone[5], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].length);

    error = SYSTEMSTRING_GetEncoding(tClone[5], (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].encoding);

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
 * @brief testCloneNonClonable
  *
  *
  *  @if REQPRO
  *  \li \b TEST 2.2
  *  \li \b REQUIREMENTS 193329 193330
  *  @endif
  *
 */
void testCloneNonClonable(void)
{
    SYSTEM_STATUS error;
    bool clonable = true;

    /* Create non-clonable object */
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length,(SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], false, &tHandle[0]);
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
 * @brief testGetBytes
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.1
  *  \li \b REQUIREMENTS 193335 151530
  *  @endif
  *
 */
void testGetBytes(void)
{
    SYSTEM_STATUS error;
    uint32_t byteLength;
    uint32_t actualLength;
    uint8_t *bufferTooSmall, *bufferOk;

    /* Create object */
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length,(SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(NULL, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetByteLength(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tString[0].length);

    bufferTooSmall = MEMMAN_API_AllocStatic(byteLength / 2U);
    CU_ASSERT_PTR_NOT_NULL(bufferTooSmall);

    error = SYSTEMSTRING_GetBytes(NULL, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength / 2U, &actualLength, bufferTooSmall);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetBytes(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength / 2U, &actualLength, bufferTooSmall);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength / 2U);
    CU_ASSERT_EQUAL(memcmp(bufferTooSmall, tString[0].bytes, (size_t)actualLength), 0);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk, tString[0].bytes, (size_t)actualLength), 0);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* DVB / ISO-8859-1 */
    error = SYSTEMSTRING_Create(tString[4].bytes, tString[4].length, (SYSTEMSTRING_Encoding)tString[4].encoding, tLanguage[4], true, &tHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[4], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetBytes(tHandle[4], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, (tString[4].length));

    error = SYSTEMSTRING_GetBytes(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk, tString[4].bytes, (size_t)actualLength), 0);

    error = SYSTEMSTRING_GetByteLength(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, (tString[4].length));

    error = SYSTEMSTRING_GetBytes(tHandle[4], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk, tString[4].bytes, (size_t)actualLength), 0);

    /* Error cases */
    error = SYSTEMSTRING_Create(tString[3].bytes, tString[3].length,(SYSTEMSTRING_Encoding)tString[3].encoding, tLanguage[3], true, &tHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetBytes(tHandle[3], SYSTEMSTRING_ENCODING_UTF8, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetBytes(tHandle[3], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = MEMMAN_API_FreeStatic(bufferTooSmall);/*to do, Error checking required*/
    error = MEMMAN_API_FreeStatic(bufferOk);

    /* Destroy objects */
    error = SYSTEMSTRING_Destroy(tHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(tHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Case of a zero-sized object */
    /* Create object */
    error = SYSTEMSTRING_Create(tString[5].bytes, tString[5].length,(SYSTEMSTRING_Encoding)tString[5].encoding, tLanguage[5], true, &tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[5], SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tString[5].length);

    error = SYSTEMSTRING_GetBytes(tHandle[5], SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk, tString[5].bytes, (size_t)actualLength), 0);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[5]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	/*Conversion to UTF8 from 8859-5 with Shekel mapping*/
	if(true==g_support_shekel_mapping)
	{
    error = SYSTEMSTRING_Create(tString[12].bytes, tString[12].length, (SYSTEMSTRING_Encoding)tString[12].encoding, tLanguage[12], true, &tHandle[12]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[12], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	    CU_ASSERT_EQUAL(byteLength,290U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[12],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_5,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);    /*Error checking required*/
    error = SYSTEMSTRING_Destroy(tHandle[12]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
	}

	if(true==g_support_shekel_mapping)
	{
		/*Conversion to UTF16 from 8859-5* with Shekel mapping*/
    error = SYSTEMSTRING_Create(tString[12].bytes, tString[12].length, (SYSTEMSTRING_Encoding)tString[12].encoding, tLanguage[12], true, &tHandle[12]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[12], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,382U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[12],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,382U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_8859_5,(size_t)382), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);
    error = SYSTEMSTRING_Destroy(tHandle[12]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to UTF16 from 8859-6*/
    error = SYSTEMSTRING_Create(tString[13].bytes, tString[13].length,(SYSTEMSTRING_Encoding)tString[13].encoding, tLanguage[13], true, &tHandle[13]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[13], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,292U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[13],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,292U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_8859_6,292U), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);
    error = SYSTEMSTRING_Destroy(tHandle[13]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
	}

        /*Conversion to UTF16 from 8859-7*/
    error = SYSTEMSTRING_Create(tString[15].bytes, tString[15].length,(SYSTEMSTRING_Encoding) tString[15].encoding, tLanguage[15], true, &tHandle[15]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[15], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,370U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[15],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,370U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_8859_7,370U), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);
    error = SYSTEMSTRING_Destroy(tHandle[15]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);


			/*Conversion to UTF16 from 8859-8 with Shekel mapping*/
	if(true==g_support_shekel_mapping)
	{
    error = SYSTEMSTRING_Create(tString[16].bytes, tString[16].length,(SYSTEMSTRING_Encoding)tString[16].encoding, tLanguage[16], true, &tHandle[16]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[16], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,306U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[16],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,306U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_8859_8,306U), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);
    error = SYSTEMSTRING_Destroy(tHandle[16]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
	}

        /*Conversion to UTF16 from 8859-9*/
    error = SYSTEMSTRING_Create(tString[17].bytes, tString[17].length, (SYSTEMSTRING_Encoding)tString[17].encoding, tLanguage[17], true, &tHandle[17]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[17], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,382U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[17],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,382U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_8859_9,382U), 0);

    error = MEMMAN_API_FreeStatic(bufferOk); /*Has to check the error*/
    error = SYSTEMSTRING_Destroy(tHandle[17]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

        /*Conversion to UTF16 from 8859-10*/
    error = SYSTEMSTRING_Create(tString[18].bytes, tString[18].length, (SYSTEMSTRING_Encoding)tString[18].encoding, tLanguage[18], true, &tHandle[18]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[18], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,382U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[18],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,382U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_8859_10,382U), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[18]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);


        /*Conversion to UTF16 from 8859-14*/
    error = SYSTEMSTRING_Create(tString[19].bytes, tString[19].length,(SYSTEMSTRING_Encoding)tString[19].encoding, tLanguage[19], true, &tHandle[19]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[19], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,382U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[19],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,382U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_8859_14,382U), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[19]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);




	/*Conversion to UTF8 from 8859-6 with Shekel mapping*/
	if(true==g_support_shekel_mapping)
	{
    error = SYSTEMSTRING_Create(tString[13].bytes, tString[13].length,(SYSTEMSTRING_Encoding)tString[13].encoding, tLanguage[13], true, &tHandle[13]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[13], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	    CU_ASSERT_EQUAL(byteLength,199U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[13],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_6,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[13]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
	}

    /*Conversion to UTF8 from Iso6937-9*/
    error = SYSTEMSTRING_Create(tString[14].bytes, tString[14].length,(SYSTEMSTRING_Encoding)tString[14].encoding, tLanguage[14], true, &tHandle[14]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[14], SYSTEMSTRING_ENCODING_UTF16, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,36U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[14],SYSTEMSTRING_ENCODING_UTF16,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf16_iso6937,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[14]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to UTF8 from 8859-7*/
    error = SYSTEMSTRING_Create(tString[15].bytes, tString[15].length,(SYSTEMSTRING_Encoding)tString[15].encoding, tLanguage[15], true, &tHandle[15]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[15], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,278U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[15],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_7,(size_t)actualLength), 0);


    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[15]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to UTF8 from 8859-8 with Shekel mapping*/
	if(true==g_support_shekel_mapping)
	{
    error = SYSTEMSTRING_Create(tString[16].bytes, tString[16].length, (SYSTEMSTRING_Encoding)tString[16].encoding, tLanguage[16], true, &tHandle[16]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[16], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	    CU_ASSERT_EQUAL(byteLength,214U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[16],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_8,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[16]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
	}

    /*Conversion to UTF8 from 8859-9*/
    error = SYSTEMSTRING_Create(tString[17].bytes, tString[17].length, (SYSTEMSTRING_Encoding)tString[17].encoding, tLanguage[17], true, &tHandle[17]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[17], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,287U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[17],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_9,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[17]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to UTF8 from 8859-10*/
    error = SYSTEMSTRING_Create(tString[18].bytes, tString[18].length, (SYSTEMSTRING_Encoding)tString[18].encoding, tLanguage[18], true, &tHandle[18]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[18], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,288U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[18],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_10,(size_t)actualLength), 0);


    error = MEMMAN_API_FreeStatic(bufferOk);
    error = SYSTEMSTRING_Destroy(tHandle[18]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

        /*Conversion to UTF8 from 8859-14*/
    error = SYSTEMSTRING_Create(tString[19].bytes, tString[19].length, (SYSTEMSTRING_Encoding)tString[19].encoding, tLanguage[19], true, &tHandle[19]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[19], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,309U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[19],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_14,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[19]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);


    /*Conversion to UTF8 from 8859-11*/
    error = SYSTEMSTRING_Create(tString[23].bytes, tString[23].length,(SYSTEMSTRING_Encoding)tString[23].encoding, tLanguage[23], true, &tHandle[23]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[23], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,358U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[23],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_11,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[23]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to UTF8 from 8859-13*/
    error = SYSTEMSTRING_Create(tString[24].bytes, tString[24].length, (SYSTEMSTRING_Encoding)tString[24].encoding, tLanguage[24], true, &tHandle[24]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[24], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,291U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[24],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_13,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[24]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to UTF8 from 8859-15*/
    error = SYSTEMSTRING_Create(tString[25].bytes, tString[25].length, (SYSTEMSTRING_Encoding)tString[25].encoding, tLanguage[25], true, &tHandle[25]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[25], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,288U);

    bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

    error = SYSTEMSTRING_GetBytes(tHandle[25],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,utf8_8859_15,(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
    error = SYSTEMSTRING_Destroy(tHandle[25]);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_Create(tString[21].bytes, tString[21].length,(SYSTEMSTRING_Encoding)tString[21].encoding,
								tLanguage[21], true, &tHandle[21]);

	error = SYSTEMSTRING_GetBytes(tHandle[21],SYSTEMSTRING_ENCODING_UTF8,50U,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, 50U);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[21]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
    /*Conversion to Base64 from ASCII (bytelength=0)*/
	error = SYSTEMSTRING_Create(tString[46].bytes, 0U, (SYSTEMSTRING_Encoding)tString[46].encoding, tLanguage[46], true, &tHandle[46]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[46], SYSTEMSTRING_ENCODING_BASE64, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,0U);

	error = SYSTEMSTRING_Destroy(tHandle[46]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);


    /*Conversion to Base64 from ASCII (2 padding characters)*/
	error = SYSTEMSTRING_Create(tString[46].bytes, tString[46].length, (SYSTEMSTRING_Encoding)tString[46].encoding, tLanguage[46], true, &tHandle[46]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[46], SYSTEMSTRING_ENCODING_BASE64, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,20U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[46],SYSTEMSTRING_ENCODING_BASE64,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[47].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[46]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to Base64 from ASCII (1 padding character)*/
	error = SYSTEMSTRING_Create(tString[48].bytes, tString[48].length, (SYSTEMSTRING_Encoding)tString[48].encoding, tLanguage[48], true, &tHandle[48]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[48], SYSTEMSTRING_ENCODING_BASE64, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,12U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[48],SYSTEMSTRING_ENCODING_BASE64,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[49].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[48]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to Base64 from ASCII (No padding characters)*/
	error = SYSTEMSTRING_Create(tString[50].bytes, tString[50].length, (SYSTEMSTRING_Encoding)tString[50].encoding, tLanguage[50], true, &tHandle[50]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[50], SYSTEMSTRING_ENCODING_BASE64, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,16U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[50],SYSTEMSTRING_ENCODING_BASE64,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[51].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[50]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to ASCII from Base64 (bytelength=0)*/
	error = SYSTEMSTRING_Create(tString[47].bytes, 0U, (SYSTEMSTRING_Encoding)tString[47].encoding, tLanguage[47], true, &tHandle[47]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[47], SYSTEMSTRING_ENCODING_ASCII, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,0U);

	error = SYSTEMSTRING_Destroy(tHandle[47]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to ASCII from Base64 (2 padding characters)*/
	error = SYSTEMSTRING_Create(tString[47].bytes, tString[47].length, (SYSTEMSTRING_Encoding)tString[47].encoding, tLanguage[47], true, &tHandle[47]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[47], SYSTEMSTRING_ENCODING_ASCII, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,13U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[47],SYSTEMSTRING_ENCODING_ASCII,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[46].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[47]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to ASCII from Base64 (1 padding character)*/
	error = SYSTEMSTRING_Create(tString[49].bytes, tString[49].length, (SYSTEMSTRING_Encoding)tString[49].encoding, tLanguage[49], true, &tHandle[49]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[49], SYSTEMSTRING_ENCODING_ASCII, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,8U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[49],SYSTEMSTRING_ENCODING_ASCII,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[48].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[49]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    /*Conversion to ASCII from Base64 (No padding characters)*/
	error = SYSTEMSTRING_Create(tString[51].bytes, tString[51].length, (SYSTEMSTRING_Encoding)tString[51].encoding, tLanguage[51], true, &tHandle[51]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[51], SYSTEMSTRING_ENCODING_ASCII, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength,12U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[51],SYSTEMSTRING_ENCODING_ASCII,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength, byteLength);
    CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[50].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[51]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to Iso6937-9 from UTF8*/
	error = SYSTEMSTRING_Create(tString[52].bytes, tString[52].length,(SYSTEMSTRING_Encoding)tString[52].encoding, tLanguage[52], true, &tHandle[52]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[52], SYSTEMSTRING_ENCODING_ISO_6937_DVB, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,20U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[52],SYSTEMSTRING_ENCODING_ISO_6937_DVB,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength, byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,iso6937_utf8,(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[52]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);


		/*Conversion to  8859-5 from UTF8 */
	error = SYSTEMSTRING_Create(tString[53].bytes, tString[53].length, (SYSTEMSTRING_Encoding)tString[53].encoding, tLanguage[53], true, &tHandle[53]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[53], SYSTEMSTRING_ENCODING_ISO_8859_5, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,141U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[53],SYSTEMSTRING_ENCODING_ISO_8859_5,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength,byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,iso8859_5_utf8,(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);	/*Error checking required*/
	error = SYSTEMSTRING_Destroy(tHandle[53]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to  8859-6 from UTF8*/
	error = SYSTEMSTRING_Create(tString[54].bytes, tString[54].length,(SYSTEMSTRING_Encoding)tString[54].encoding, tLanguage[54], true, &tHandle[54]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[54], SYSTEMSTRING_ENCODING_ISO_8859_6, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,97U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[54],SYSTEMSTRING_ENCODING_ISO_8859_6,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength, byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,iso8859_6_utf8,(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[54]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to 8859-8 from UTF8 */
	error = SYSTEMSTRING_Create(tString[55].bytes, tString[55].length, (SYSTEMSTRING_Encoding)tString[55].encoding, tLanguage[55], true, &tHandle[55]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[55], SYSTEMSTRING_ENCODING_ISO_8859_8, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,104U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[55],SYSTEMSTRING_ENCODING_ISO_8859_8,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength, byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,iso8859_8_utf8,(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[55]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to 8859-9 from UTF8 */
	error = SYSTEMSTRING_Create(tString[56].bytes, tString[56].length, (SYSTEMSTRING_Encoding)tString[56].encoding, tLanguage[56], true, &tHandle[56]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[56], SYSTEMSTRING_ENCODING_ISO_8859_9, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,142U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[56],SYSTEMSTRING_ENCODING_ISO_8859_9,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength, byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,iso8859_9_utf8,(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[56]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to 8859-4 from UTF8 */
	error = SYSTEMSTRING_Create(tString[57].bytes, tString[57].length, (SYSTEMSTRING_Encoding)tString[57].encoding, tLanguage[57], true, &tHandle[57]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[57], SYSTEMSTRING_ENCODING_ISO_8859_4, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,24U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[57],SYSTEMSTRING_ENCODING_ISO_8859_4,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength, byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,iso8859_4_utf8,(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[57]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);


	/*Conversion to  8859-6 from UTF16*/
	error = SYSTEMSTRING_Create(tString[58].bytes, tString[58].length,(SYSTEMSTRING_Encoding)tString[58].encoding, tLanguage[58], true, &tHandle[58]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[58], SYSTEMSTRING_ENCODING_ISO_8859_6, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,64U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[58],SYSTEMSTRING_ENCODING_ISO_8859_6,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength, byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,iso8859_6_utf16,(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[58]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Failure case for Conversion to  8859-6 from UTF8*/
	error = SYSTEMSTRING_Create(tString[59].bytes, tString[59].length,(SYSTEMSTRING_Encoding)tString[59].encoding, tLanguage[59], true, &tHandle[59]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	bufferOk = MEMMAN_API_AllocStatic(10U);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[59],SYSTEMSTRING_ENCODING_ISO_8859_6,10U,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	/*Failure case for Conversion to  8859-4 from UTF8*/
	error = SYSTEMSTRING_GetBytes(tHandle[59],SYSTEMSTRING_ENCODING_ISO_8859_4,10U,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	/*Failure case for Conversion to  8859-5 from UTF8*/
	error = SYSTEMSTRING_GetBytes(tHandle[59],SYSTEMSTRING_ENCODING_ISO_8859_5,10U,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	/*Failure case for Conversion to  8859-8 from UTF8*/
	error = SYSTEMSTRING_GetBytes(tHandle[59],SYSTEMSTRING_ENCODING_ISO_8859_8,10U,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	/*Failure case for Conversion to  8859-9 from UTF8*/
	error = SYSTEMSTRING_GetBytes(tHandle[59],SYSTEMSTRING_ENCODING_ISO_8859_9,10U,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	/*Failure case for Conversion to  ISO 6937 from UTF8*/
	error = SYSTEMSTRING_GetBytes(tHandle[59],SYSTEMSTRING_ENCODING_ISO_6937_DVB,10U,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
		error = SYSTEMSTRING_Destroy(tHandle[59]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);


	/*Conversion to Latin1 from UTF8 (with input having a 2 byte invalid character)-- should fail*/
	error = SYSTEMSTRING_Create(tString[60].bytes, tString[60].length, (SYSTEMSTRING_Encoding)tString[60].encoding, tLanguage[60], true, &tHandle[60]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetBytes(tHandle[60],SYSTEMSTRING_ENCODING_ISO_8859_1,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	error = SYSTEMSTRING_Destroy(tHandle[60]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to Latin1 from UTF8 (with input having a 3 byte invalid character)-- should fail*/
	error = SYSTEMSTRING_Create(tString[61].bytes, tString[61].length, (SYSTEMSTRING_Encoding)tString[61].encoding, tLanguage[61], true, &tHandle[61]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetBytes(tHandle[61],SYSTEMSTRING_ENCODING_ISO_8859_1,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

	error = SYSTEMSTRING_Destroy(tHandle[61]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to Latin1 from UTF8 (with input having valid bytes)-- should succeed*/
	error = SYSTEMSTRING_Create(tString[62].bytes, tString[62].length, (SYSTEMSTRING_Encoding)tString[62].encoding, tLanguage[62], true, &tHandle[62]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[62], SYSTEMSTRING_ENCODING_ISO_8859_1, &byteLength);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,15U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
	CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[62],SYSTEMSTRING_ENCODING_ISO_8859_1,byteLength,&actualLength, bufferOk);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(actualLength, byteLength);
	CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[63].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);/*Has to check error */
	error = SYSTEMSTRING_Destroy(tHandle[62]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

	/*Conversion to UTF8 from DVB (with input bytes for the string "Zee Café")*/
	error = SYSTEMSTRING_Create(tString[64].bytes, tString[64].length,(SYSTEMSTRING_Encoding)tString[64].encoding, tLanguage[64], true, &tHandle[64]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	error = SYSTEMSTRING_GetByteLength(tHandle[64], SYSTEMSTRING_ENCODING_UTF8, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	CU_ASSERT_EQUAL(byteLength,9U);

	bufferOk = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(bufferOk);

	error = SYSTEMSTRING_GetBytes(tHandle[64],SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength, bufferOk);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(actualLength,9U);
    CU_ASSERT_EQUAL(memcmp(bufferOk,&(tString[65].bytes[0]),(size_t)actualLength), 0);

	error = MEMMAN_API_FreeStatic(bufferOk);
	error = SYSTEMSTRING_Destroy(tHandle[64]);
	CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

}

/**
 * @brief testSerialize
  *
  *
  *  @if REQPRO
  *  \li \b TEST 4.1
  *  \li \b REQUIREMENTS 193324 193325 193331 193332 193333 193334 193335 202086 202087 202088
  *  @endif
  *
 */
void testSerialize(void)
{

/*lint --e{960}*/#define BUFLEN 80U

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
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length,(SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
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
    CU_ASSERT_EQUAL(result, tString[0].length);

    error = SYSTEMSTRING_GetCharacterLength(handle, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[0].length);

    error = SYSTEMSTRING_GetEncoding(handle, (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[0].encoding);

    error = SYSTEMSTRING_GetLanguage(handle, &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[0], &equal);   /*Has to check error */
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
    error = SYSTEMSTRING_Create(tString[5].bytes, tString[5].length, (SYSTEMSTRING_Encoding)tString[5].encoding, tLanguage[5], true, &tHandle[5]);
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
    CU_ASSERT_EQUAL(result, tString[5].length);

    error = SYSTEMSTRING_GetCharacterLength(handle, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].length);

    error = SYSTEMSTRING_GetEncoding(handle, (SYSTEMSTRING_Encoding *) &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, tString[5].encoding);

    error = SYSTEMSTRING_GetLanguage(handle, &language);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMLANG_Compare(&language, &tLanguage[5], &equal);/*Has to check error */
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
 * @brief testEquals
  *
  *
  *  @if REQPRO
  *  \li \b TEST 5.1
  *  \li \b REQUIREMENTS 202089
  *  @endif
  *
 */
void testEquals(void)
{
    SYSTEM_STATUS error;
    bool equal;
    SYSTEMSTRING_Handle otherHandle[5];

    error = SYSTEMSTRING_Equals(NULL, NULL, &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /* Create object */
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Clone a clonable object */
    error = SYSTEMSTRING_Clone(tHandle[0], &tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Compare that clone with source object */
    error = SYSTEMSTRING_Equals(tClone[0], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, true);

    /* Create other objects */
    error = SYSTEMSTRING_Create(tString[2].bytes, tString[2].length, (SYSTEMSTRING_Encoding)tString[2].encoding, tLanguage[2], true, &otherHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, SYSTEMSTRING_ENCODING_ISO_8859_6, tLanguage[0], true, &otherHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], false, &otherHandle[2]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[1], true, &otherHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[6].bytes, tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &otherHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Compare with objects that are different */
    error = SYSTEMSTRING_Equals(otherHandle[0], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, false);

    error = SYSTEMSTRING_Equals(otherHandle[1], tHandle[0], &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(equal, false);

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

/**
 * @brief testCompare
  *
  *
  *  @if REQPRO
  *  \li \b TEST 5.2
  *  \li \b REQUIREMENTS 202089
  *  @endif
  *
 */
void testCompare(void)
{
    SYSTEM_STATUS error;
    SYSTEMSTRING_CompareResult result;
    SYSTEMSTRING_Handle otherHandle[5];

    /* Create object */
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Clone a clonable object */
    error = SYSTEMSTRING_Clone(tHandle[0], &tClone[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Compare that clone with source object */
    error = SYSTEMSTRING_Compare(tClone[0], tHandle[0],tLanguage[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, SYSTEMSTRING_COMPARE_RESULT_EQUAL);

    /* Create other objects */
    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, SYSTEMSTRING_ENCODING_UTF8, tLanguage[0], true, &otherHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length, SYSTEMSTRING_ENCODING_UTF16, tLanguage[0], true, &otherHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Compare two string with different encoding  Compare should fail*/
    error = SYSTEMSTRING_Compare(otherHandle[0], otherHandle[1],tLanguage[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

    /* Create other objects */
    error = SYSTEMSTRING_Create(tString[43].bytes, tString[43].length, SYSTEMSTRING_ENCODING_UTF8, tLanguage[43], true, &otherHandle[2]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[44].bytes, tString[44].length, SYSTEMSTRING_ENCODING_UTF8, tLanguage[43], true, &otherHandle[3]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[45].bytes, tString[45].length, SYSTEMSTRING_ENCODING_UTF8, tLanguage[43], true, &otherHandle[4]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Compare two string with different language*/
    error = SYSTEMSTRING_Compare(otherHandle[0], otherHandle[2],tLanguage[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, SYSTEMSTRING_COMPARE_RESULT_EQUAL);

    /* Compare two strings: which second string is greater*/
    error = SYSTEMSTRING_Compare(otherHandle[2], otherHandle[3],tLanguage[43], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, SYSTEMSTRING_COMPARE_RESULT_GREATER);

    /* Compare two strings: which second string is lesser*/
    error = SYSTEMSTRING_Compare(otherHandle[3], otherHandle[2],tLanguage[43], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, SYSTEMSTRING_COMPARE_RESULT_LESSER);

    /* Compare that clone with source object */
    error = SYSTEMSTRING_Compare(otherHandle[2], otherHandle[4],tLanguage[43], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, SYSTEMSTRING_COMPARE_RESULT_GREATER);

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

/* @brief testEmphasized
*
*
*@if REQPRO
*\li \b TEST 6.1
*\li \b REQUIREMENTS 202090 202091 202092
*@endif
*
**/

void testEmphasized(void)
{
    SYSTEM_STATUS error;
    uint8_t result;
    uint8_t emph_index = 0U;
    uint32_t byteLength = 0U;
    uint32_t actualLength;
    uint8_t *buffer;
    uint8_t tmpbuf[10];
    SYSTEMSTRING_Handle handle = NULL;

    /* Testing  CQ192022*/
    error = SYSTEMSTRING_Create(service_name,25U,SYSTEMSTRING_ENCODING_DVB,tLanguage[11U],
                                true,&handle);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
    /* Test Emphasized apis*/
    error = SYSTEMSTRING_GetEmphasizedStringsCount(handle,&result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetEmphasizedByteLengthAt(handle,emph_index,SYSTEMSTRING_ENCODING_UTF8,&byteLength);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    buffer = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(buffer);

    error=SYSTEMSTRING_GetEmphasizedBytesAt(handle,emph_index,SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength,buffer);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = MEMMAN_API_FreeStatic(buffer);  /*Has to check error */
    error = SYSTEMSTRING_GetEmphasizedByteLengthAt(handle,emph_index+1U,SYSTEMSTRING_ENCODING_UTF8,&byteLength);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);

    buffer = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(buffer);

    error = SYSTEMSTRING_GetEmphasizedBytesAt(handle,emph_index+1U,SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength,buffer);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = MEMMAN_API_FreeStatic(buffer);/*Has to check error */

    error = SYSTEMSTRING_GetEmphasizedByteLengthAt(handle,emph_index+2U,SYSTEMSTRING_ENCODING_UTF8,&byteLength);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_OK);
    buffer = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(buffer);

    error = SYSTEMSTRING_GetEmphasizedBytesAt(handle,emph_index+2U,SYSTEMSTRING_ENCODING_UTF8,byteLength,&actualLength,buffer);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = MEMMAN_API_FreeStatic(buffer);

    error = SYSTEMSTRING_Destroy(handle);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    /*-----------end-----------*/

    /* Create other objects */
    error = SYSTEMSTRING_Create(tString[11].bytes, tString[11].length,(SYSTEMSTRING_Encoding)tString[11].encoding, tLanguage[11], true, &tHandle[11]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Test Emphasized apis*/
    error = SYSTEMSTRING_GetEmphasizedStringsCount(tHandle[11],NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /*Test Error codes*/
    error = SYSTEMSTRING_GetEmphasizedByteLengthAt(NULL,emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_GetEmphasizedByteLengthAt(tHandle[11],emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,NULL);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_GetEmphasizedByteLengthAt(tHandle[11],emph_index,(SYSTEMSTRING_Encoding)0,&byteLength);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_GetEmphasizedBytesAt(NULL,emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,byteLength,&actualLength,tmpbuf);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_GetEmphasizedBytesAt(tHandle[11],emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,byteLength,&actualLength,NULL);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_GetEmphasizedBytesAt(tHandle[11],emph_index,(SYSTEMSTRING_Encoding)0,byteLength,&actualLength,tmpbuf);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    /*---------------*/

    error = SYSTEMSTRING_GetEmphasizedStringsCount(tHandle[11],&result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(2U,result);


    error = SYSTEMSTRING_GetEmphasizedByteLengthAt( tHandle[11],emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(8U,byteLength);


    buffer = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(buffer);

    error = SYSTEMSTRING_GetEmphasizedBytesAt(tHandle[11],emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,byteLength,&actualLength,buffer);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(memcmp(buffer, &tString[11].bytes[5],(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(buffer);/*Has to check error */

    error = SYSTEMSTRING_GetEmphasizedByteLengthAt( tHandle[11],emph_index + 1U,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(8U,byteLength);

    buffer = MEMMAN_API_AllocStatic(byteLength);
    CU_ASSERT_PTR_NOT_NULL(buffer);

    error = SYSTEMSTRING_GetEmphasizedBytesAt(tHandle[11],emph_index+1U,SYSTEMSTRING_ENCODING_UNCHANGED,byteLength,&actualLength,buffer);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(memcmp(buffer, &tString[11].bytes[24],(size_t)actualLength), 0);

    error = MEMMAN_API_FreeStatic(buffer);/*Has to check error */

    error = SYSTEMSTRING_GetEmphasizedByteLengthAt( tHandle[11],emph_index + 2U,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
    CU_ASSERT_EQUAL(error,SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_GetEmphasizedByteLengthAt( tHandle[11],emph_index + 3U,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_Destroy(tHandle[11]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /*test emphasized with random control codes placed*/
    error = SYSTEMSTRING_Create(tString[20].bytes, tString[20].length,(SYSTEMSTRING_Encoding)tString[20].encoding,
                                tLanguage[20], true, &tHandle[20]);
	CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetEmphasizedStringsCount(tHandle[20],&result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(2U,result);

     error = SYSTEMSTRING_GetEmphasizedByteLengthAt( tHandle[20],emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
     CU_ASSERT_EQUAL(8U,byteLength);

     error = SYSTEMSTRING_GetEmphasizedByteLengthAt(tHandle[20],emph_index + 1U,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
     CU_ASSERT_EQUAL(8U,byteLength);

     error = SYSTEMSTRING_Destroy(tHandle[20]);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);


     /*test emphasized with UTF8 stream*/
    error = SYSTEMSTRING_Create(tString[21].bytes, tString[21].length,(SYSTEMSTRING_Encoding)tString[21].encoding,
                                tLanguage[21], true, &tHandle[21]);

    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_GetEmphasizedStringsCount(tHandle[21],&result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(2U,result);

     error = SYSTEMSTRING_GetEmphasizedByteLengthAt( tHandle[21],emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
     CU_ASSERT_EQUAL(4U,byteLength);

     error = SYSTEMSTRING_GetEmphasizedByteLengthAt(tHandle[21],emph_index + 1U,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
     CU_ASSERT_EQUAL(6U,byteLength);

     error = SYSTEMSTRING_Destroy(tHandle[21]);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

         /*test emphasized with UTF16 stream*/
    error = SYSTEMSTRING_Create(tString[22].bytes, tString[22].length,(SYSTEMSTRING_Encoding)tString[22].encoding,
                                tLanguage[22], true, &tHandle[22]);

    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_GetEmphasizedStringsCount(tHandle[22],&result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(2U,result);

     error = SYSTEMSTRING_GetEmphasizedByteLengthAt( tHandle[22],emph_index,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
     CU_ASSERT_EQUAL(4U,byteLength);

     error = SYSTEMSTRING_GetEmphasizedByteLengthAt(tHandle[22],emph_index + 1U,SYSTEMSTRING_ENCODING_UNCHANGED,&byteLength);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
     CU_ASSERT_EQUAL(6U,byteLength);

     error = SYSTEMSTRING_Destroy(tHandle[22]);
     CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
}
#if 0

void CheckMemory(void)
{
    MEMMAN_API_MemoryPoolHandle *pool;
    SYSTEMCONFIG_HANDLE configHandle;
    SYSTEM_STATUS status;
    char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t poolNameLen = MEMMAN_API_MAX_POOL_NAME_LEN;
    bool useDefaultParam = false;

    status = SYSTEMCONFIG_OpenFile("systemstring.cfg", &configHandle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        useDefaultParam = true;
    }
    else
    {
        status = SYSTEMCONFIG_GetStringValue(configHandle, MEMORY_POOL_SECTION_NAME,
                "POOL_NAME", &poolNameLen, poolName);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            useDefaultParam = true;
        }

        status = SYSTEMCONFIG_CloseFile(configHandle);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            /* Display error message */
        }
    }

    if (useDefaultParam)
    {
        strncpy(poolName, SYSTEMSTRING_DEFAULT_POOL_NAME,
                SYSTEMSTRING_DEFAULT_POOL_NAME_LEN);
        poolName[SYSTEMSTRING_DEFAULT_POOL_NAME_LEN] = '\0';
    }

    status = MEMMAN_API_MemoryPoolCreateP(&pool, poolName, 0U, NULL, 1024U,
            MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0U);
    if (status == MEMMAN_API_STATUS_POOL_EXISTS)
    {
        /* Check Memory */
        status = MEMMAN_API_CheckMemoryP(pool,(int32_t)MEMMAN_API_MEMSTATUS_BLOCKS);
        CU_ASSERT_EQUAL(status, MEMMAN_API_STATUS_OK);
        status = MEMMAN_API_MemoryPoolDestroyP(pool);
        CU_ASSERT_EQUAL(status, MEMMAN_API_STATUS_POOL_STILL_SHARED);
    }
    else
    {
        CU_FAIL("Could not check memory");
        status = MEMMAN_API_MemoryPoolDestroyP(pool);
        CU_ASSERT_EQUAL(status, MEMMAN_API_STATUS_OK);
    }
}

#endif
void testNULLHandle(void)
{
    SYSTEM_STATUS error = SYSTEMSTRING_STATUS_OK;

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length,(SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetEncoding(NULL,NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetBytes(tHandle[0], SYSTEMSTRING_ENCODING_UNCHANGED, 0U, NULL, NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetLanguage(NULL,NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetCharacterLength(NULL, NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_Serialize(NULL,NULL,NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_DeSerialize(NULL,NULL, NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_Serialize(tHandle[0],NULL,NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);


    error = SYSTEMSTRING_DeSerialize(&tHandle[0],NULL, NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_Destroy(NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_Destroy(tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);



}

void testCodeCoverage(void)
{

    SYSTEM_STATUS error;
    bool equal;
    uint32_t byteLength= 0U;
    uint32_t buffer_length1 = 0U;
    uint8_t buffer[50];


    /* Create object */
    error = SYSTEMSTRING_Create(NULL    , tString[0].length, (SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_Create(tString[0].bytes, tString[0].length,(SYSTEMSTRING_Encoding)tString[0].encoding, tLanguage[0], true, &tHandle[0]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(tHandle[0],(SYSTEMSTRING_Encoding)tString[0].encoding, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(byteLength, tString[0].length);

    error = SYSTEMSTRING_IsClonable(NULL, &equal);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    error = SYSTEMSTRING_GetByteLength(tHandle[0],(SYSTEMSTRING_Encoding)SYSTEMSTRING_ENCODING_ISO_8859_13, &byteLength);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_Serialize(tHandle[0], buffer, &buffer_length1);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_BUFFER_TOO_SMALL);




}

void testLocalFunctions(void)
{
    uint32_t pwc = 0U;
    uint16_t length1 = 43U,length0 = 43U,lenght2 = 88U,length22 = 88U,length23 = 183U;

    if (SYSTEMSTRING_UTF8toUCS(&pwc, tString[0].bytes, 1U) == 0U)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }

    if (SYSTEMSTRING_UTF8toUCS(&pwc, tString[22].bytes,  1U) == 0U)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }

    if (SYSTEMSTRING_UTF8toUCS(&pwc, tString[23].bytes, 1U) == 0U)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }

    if (SYSTEMSTRING_UTF8toUCS(&pwc, tString[2].bytes, 1U) == 0U)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }

    if (SYSTEMSTRING_GetBytesCountUTF8toUCS( tString[0].bytes, &length0) != true)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }
    if (SYSTEMSTRING_GetBytesCountUTF8toUCS( tString[22].bytes,  &length22)  != true)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }

    if (SYSTEMSTRING_GetBytesCountUTF8toUCS(tString[23].bytes, &length23)  != true)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }

    if (SYSTEMSTRING_GetBytesCountUTF8toUCS( tString[2].bytes, &lenght2) != true)
    {
        printf("SYSTEMSTRING_UTF8toUCS returns 0");
    }

    if(SYSTEMSTRING_GetBytesCountUTF8toUCS(tString[1].bytes, &length1) != true)
    {
        printf("SYSTEMSTRING_GetBytesCountUTF8toUCS returns false");
    }

    if(SYSTEMSTRING_iso8859_1_touni(&pwc, tString[1].bytes, length1) != 1U)
    {
        printf("SYSTEMSTRING_iso8859_1_touni returns false");
    }
    if(SYSTEMSTRING_iso8859_2_touni(&pwc, tString[1].bytes, length1) != 1U)
    {
        printf("SYSTEMSTRING_iso8859_2_touni returns false");
    }

    if(SYSTEMSTRING_iso8859_2_touni(&pwc, tString[21].bytes,  length1) != 1U)
    {
        printf("SYSTEMSTRING_iso8859_2_touni returns false");
    }

    if(SYSTEMSTRING_iso8859_3_touni(&pwc, tString[21].bytes, length1) != 1U)
    {
        printf("SYSTEMSTRING_iso8859_3_touni returns false");
    }

    if(SYSTEMSTRING_iso8859_3_touni(&pwc, tString[1].bytes, length1) != 1U)
    {
        printf("SYSTEMSTRING_iso8859_3_touni returns false");
    }

    if(SYSTEMSTRING_iso8859_4_touni(&pwc, tString[21].bytes, length1) != 1U)
    {
        printf("SYSTEMSTRING_iso8859_4_touni returns false");
    }

    if(SYSTEMSTRING_iso8859_4_touni(&pwc, tString[1].bytes, length1) != 1U)
    {
        printf("SYSTEMSTRING_iso8859_4_touni returns false");
    }

    if(SYSTEMSTRING_ksc5601_touni(&pwc, tString[27].bytes, 2U) != 1U)
    {
        printf("SYSTEMSTRING_ksc5601_touni returns false");
    }
    if(SYSTEMSTRING_ksc5601_touni(&pwc, tString[26].bytes, 2U) != 1U)
    {
        printf("SYSTEMSTRING_ksc5601_touni returns false");
    }

    if(SYSTEMSTRING_gb2312_touni(&pwc, tString[27].bytes, 2U) != 1U)
    {
        printf("SYSTEMSTRING_ksc5601_touni returns false");
    }
    if(SYSTEMSTRING_gb2312_touni(&pwc, tString[26].bytes, 2U) != 1U)
    {
        printf("SYSTEMSTRING_ksc5601_touni returns false");
    }

    if(SYSTEMSTRING_big5_touni(&pwc, tString[28].bytes, 2U) != 1U)
    {
        printf("SYSTEMSTRING_ksc5601_touni returns false");
    }

}



void testStringWithsingleControlChar(void)
{
    uint8_t encodedString[1],buffer[30];
    uint32_t result = 0U;
    SYSTEMSTRING_Handle handle;
    SYSTEM_STATUS error = SYSTEMSTRING_STATUS_OK;
    encodedString[0] = 5U;

    error = SYSTEMSTRING_Create(encodedString, 1U, SYSTEMSTRING_ENCODING_ISO_8859_1, 2U, true, &handle);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UNCHANGED, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, 1U);

    error = SYSTEMSTRING_GetBytes(handle, SYSTEMSTRING_ENCODING_UNCHANGED, result, &result,buffer);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

}

void testSYSTEMSTRING_GetVersionString(void)
{
  char pStaticVersionString[100];
  (void)    SYSTEMSTRING_GetVersionString(pStaticVersionString);

  printf("Version String:%s\n",pStaticVersionString);
}

/**
 * @brief testGetCharacterAt
  *
  *
  *  @if REQPRO
  *  \li \b TEST 9.1
  *  \li \b REQUIREMENTS 193324 193325 193331 193332 193333 193334 193335 202086 202087 202088
  *  @endif
  *
 */
void testGetCharacterAt(void)
{
    SYSTEMSTRING_Character result;
    SYSTEM_STATUS error;

	SYSTEM_STRING_TEST_PRINT(("testGetCharacterAt calling Create\n"));
    error = SYSTEMSTRING_Create(tString[1].bytes, tString[1].length,(SYSTEMSTRING_Encoding)tString[1].encoding, tLanguage[1], true, &tHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	SYSTEM_STRING_TEST_PRINT(("testGetCharacterAt calling CharacterAt NULL\n"));
    /* Passing an invalid handle should return NULL pointer */
    error = SYSTEMSTRING_GetCharacterAt(NULL, 3U, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

	SYSTEM_STRING_TEST_PRINT(("testGetCharacterAt calling CharacterAt tHandle[1]\n"));
    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 3U, NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /*Trying to get the character at the first position should be successful */
    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 0U, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result.size, 1U);
    CU_ASSERT_EQUAL(result.bytes[0], tString[1].bytes[0]);

    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 3U, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result.size, 1U);
    CU_ASSERT_EQUAL(result.bytes[0], tString[1].bytes[3]);

    /* Trying to get a character at a position greater than the bytelength should fail */
    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 44U, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

    /*Trying to get the character at the last position should be successful */
    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 42U, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result.size, 1U);
    CU_ASSERT_EQUAL(result.bytes[0], tString[1].bytes[42]);

	SYSTEM_STRING_TEST_PRINT(("testGetCharacterAt Input size %d byte 0x%x encoding %d\n", tString[29].length, tString[29].bytes[0], tString[29].encoding));
    error = SYSTEMSTRING_Create(tString[29].bytes, tString[29].length,(SYSTEMSTRING_Encoding)tString[29].encoding, tLanguage[29], true, &tHandle[29]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

	SYSTEM_STRING_TEST_PRINT(("testGetCharacterAt calling CharacterAt tHandle[29]\n"));
    error = SYSTEMSTRING_GetCharacterAt(tHandle[29], 1U, &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
	SYSTEM_STRING_TEST_PRINT(("testGetCharacterAt size %d byte 0x%x\n", result.size, result.bytes[0]));
    CU_ASSERT_EQUAL(result.size, 2U);
    CU_ASSERT_EQUAL(result.bytes[0], tString[29].bytes[4]);
    CU_ASSERT_EQUAL(result.bytes[1], tString[29].bytes[5]);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(tHandle[29]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

}


/**
 * @brief testCharacterCompare
  *
  *
  *  @if REQPRO
  *  \li \b TEST 9.2
  *  \li \b REQUIREMENTS 193324 193325 193331 193332 193333 193334 193335 202086 202087 202088
  *  @endif
  *
 */
void testCharacterCompare(void)
{
    SYSTEMSTRING_Character result1;
    SYSTEMSTRING_Character result2;
    SYSTEMSTRING_Character result3;
    SYSTEMSTRING_Character result4;
    SYSTEMSTRING_Character result5 = { 4U, {0U, 0U, 0U} };
    int value = 0;
    SYSTEM_STATUS error;

    error = SYSTEMSTRING_Create(tString[1].bytes, tString[1].length,(SYSTEMSTRING_Encoding)tString[1].encoding, tLanguage[1], true, &tHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_Create(tString[29].bytes, tString[29].length,(SYSTEMSTRING_Encoding)tString[29].encoding, tLanguage[29], true, &tHandle[29]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 3U, &result1);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 19U, &result2);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetCharacterAt(tHandle[1], 5U, &result3);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_GetCharacterAt(tHandle[29], 1U, &result4);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    error = SYSTEMSTRING_CharacterCompare(result1, result2, (SYSTEMSTRING_Encoding)tString[1].encoding, tLanguage[1], &value);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(value, 0);

    error = SYSTEMSTRING_CharacterCompare(result1, result3, (SYSTEMSTRING_Encoding)tString[1].encoding, tLanguage[1], &value);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(value, 0);

    error = SYSTEMSTRING_CharacterCompare(result1, result3, (SYSTEMSTRING_Encoding)tString[1].encoding, tLanguage[1], NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /* Trying to pass size greater than 3 should fail */
    error = SYSTEMSTRING_CharacterCompare(result5, result4, (SYSTEMSTRING_Encoding)tString[1].encoding, tLanguage[1], &value);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    error = SYSTEMSTRING_CharacterCompare(result1, result4, (SYSTEMSTRING_Encoding)tString[1].encoding, tLanguage[1], &value);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_FAILED);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[1]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(tHandle[29]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

}

/**
 * @brief testToUpper
  *
  *
  *
  *
  *
  *  @endif
  *
 */
void testToUpper(void)
{
    SYSTEM_STATUS error;
    SYSTEMSTRING_CompareResult result;
    SYSTEMSTRING_Handle toUppercaseString;
    SYSTEMSTRING_Handle toWrongEncodedString;

    /* Create object */
    error = SYSTEMSTRING_Create(tString[66].bytes, tString[66].length, (SYSTEMSTRING_Encoding)tString[66].encoding, tLanguage[0], true, &tHandle[66]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /*Sending a NULL Output Handle*/
    error = SYSTEMSTRING_ConvertToUpper(tHandle[66], NULL);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /* Sending a NULL Input String Handle */
    error = SYSTEMSTRING_ConvertToUpper(NULL, &toUppercaseString);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_NULL_POINTER);

    /* Create object  of wrong encoded string*/
    error = SYSTEMSTRING_Create(tString[66].bytes, tString[66].length, SYSTEMSTRING_ENCODING_DVB, tLanguage[0], true, &toWrongEncodedString);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Sending correct Handles with WRONG encodings*/
    error = SYSTEMSTRING_ConvertToUpper(toWrongEncodedString, &toUppercaseString);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_INVALID_PARAMETER);

    /* Sending correct Handles with correct encodings*/
    error = SYSTEMSTRING_ConvertToUpper(tHandle[66], &toUppercaseString);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Creating Object of expected string */
    error = SYSTEMSTRING_Create(tString[67].bytes, tString[67].length, (SYSTEMSTRING_Encoding)tString[67].encoding, tLanguage[0], true, &tHandle[67]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

    /* Comparing Got SystemString Handle with Expected SystemString Handle*/
    error = SYSTEMSTRING_Compare(tHandle[67],toUppercaseString, tLanguage[0], &result);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    CU_ASSERT_EQUAL(result, SYSTEMSTRING_COMPARE_RESULT_EQUAL);

    /* Destroy object */
    error = SYSTEMSTRING_Destroy(tHandle[66]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(toWrongEncodedString);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);
    error = SYSTEMSTRING_Destroy(tHandle[67]);
    CU_ASSERT_EQUAL(error, SYSTEMSTRING_STATUS_OK);

}
int initSystemstringSuite(void)
{




    int32_t lang_index = 0;
    SYSTEM_STATUS error;

    printf("initSystemstringSuite called\n");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
    {
        printf("\nSYSTEMUTIL_THR_Init  failed\n\n");
    }

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetProcessName("MW_Process", 11U))
    {
        printf("\nSYSTEMUTIL_THR_SetProcessName  failed\n\n");
    }


    error = SYSTEMSTRING_Init();    /*Has to check the error*/
    if(SYSTEMSTRING_STATUS_OK != error)
    {
    printf("\nSYSTEMSTRING_Init  failed\n\n");
    return 1;
    }

    error = MEMMAN_API_MemoryInit(NULL, 1024U, MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0U);/*Has to check error */
    if(MEMMAN_API_STATUS_OK != error)
    {
    printf("\n MEMMAN_API_MemoryInit  failed\n\n");
        return 1;
    }
    for (lang_index = 0; lang_index < tStringSize; lang_index++)
    {
        if (lang_index % 2)
        {
            /*lint --e{534}*/SYSTEMLANG_Set((SYSTEMLANG_ISO639 *) &tLanguage[lang_index], (SYSTEMLANG_ISO639 *) SYSTEMLANG_ISO639_ENGLISH);
        }
        else
        {
            /*lint --e{534}*/SYSTEMLANG_Set((SYSTEMLANG_ISO639 *) &tLanguage[lang_index], (SYSTEMLANG_ISO639 *) SYSTEMLANG_ISO639_FRENCH);
        }
    }

    return 0;
}

int termSystemstringSuite(void)
{
    SYSTEM_STATUS error = SYSTEMSTRING_STATUS_OK;

    (void)SYSTEMUTIL_THR_Term();

       error = SYSTEMSTRING_Term();
    if(error != SYSTEMSTRING_STATUS_OK)
    {
        /* misra */
    }
    return 0;
}

CU_ErrorCode addSystemstringTests(CU_pSuite pSuite)
{
    CU_pTest pT_Run;

    pT_Run = CU_add_test(pSuite, "1.1 Create object, wrong parameters", testCreateWrongParam);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }
    pT_Run = CU_add_test(pSuite, "1.2 Create object", testCreate);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "2.1 Clone object", testClone);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "2.2 Clone non clonable object", testCloneNonClonable);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "3.1 GetBytes", testGetBytes);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "4.1 Serialize", testSerialize);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }



    pT_Run = CU_add_test(pSuite, "5.1 Equals", testEquals);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "5.2 Compare", testCompare);
	if(pT_Run == NULL)
	{
        CU_cleanup_registry();
        return CU_get_error();
	}

    pT_Run = CU_add_test(pSuite, "6.1 Emphasized strings", testEmphasized);
    if(pT_Run == NULL )
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

#if 0

    pT_Run = CU_add_test(pSuite, "7.1 Check Memory", CheckMemory);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }
#endif

    pT_Run = CU_add_test(pSuite, "8.2 testNULLHandle", testNULLHandle);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "8.3 testCodeCoverage", testCodeCoverage);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }



    pT_Run = CU_add_test(pSuite, "8.4 testLocalFunctions", testLocalFunctions);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    pT_Run = CU_add_test(pSuite, "8.5 testStringWithsingleControlChar", testStringWithsingleControlChar);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }


    pT_Run = CU_add_test(pSuite, "8.6 testSYSTEMSTRING_GetVersionString", testSYSTEMSTRING_GetVersionString);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "9.1 testSYSTEMSTRING_testGetCharacterAt", testGetCharacterAt);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
    return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "9.2 testSYSTEMSTRING_testCharacterCompare", testCharacterCompare);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
    return CU_get_error();
}

    pT_Run = CU_add_test(pSuite, "10.1 testSYSTEMSTRING_testToUpper", testToUpper);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }
	return CU_get_error();

}

int32_t systemstring_test_main(void)
{
    CU_pSuite pSuite = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

#ifdef USE_PLUGFS
    XStorePartitionInfo x_partition_info;
    XStoreMountPoint    x_mount_point;
#endif /* USE_PLUGFS */

	SYSTEM_STRING_TEST_PRINT(("systemstring_test_main enter\n"));

    /* initialize the CUnit test registry */
    if (CUE_SUCCESS != CU_initialize_registry())
    {
		SYSTEM_STRING_TEST_PRINT(("CU_initialize_registry failed\n"));
        return (int32_t)CU_get_error();
    }

	SYSTEM_STRING_TEST_PRINT(("CU_initialize_registry finished\n"));

    /* add a suite to the registry */
    pSuite = CU_add_suite("SYSTEMSTRING Suite", initSystemstringSuite, termSystemstringSuite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return (int32_t)CU_get_error();
    }

	SYSTEM_STRING_TEST_PRINT(("CU_add_suite finished\n"));
   /*
    * enable any one test at a time (addSystemstringTests or addSystemstringLongTests)
    * otherwise the output file will not get generated.
    */
#if 1
    /* add systemstring tests to the suite */
    if (CUE_SUCCESS != addSystemstringTests(pSuite))
    {
		SYSTEM_STRING_TEST_PRINT(("addSystemstringTests failed\n"));
        return (int32_t)CU_get_error();
    }

	SYSTEM_STRING_TEST_PRINT(("addSystemstringTests finished\n"));
#else
    if (CUE_SUCCESS != addSystemstringLongTests(pSuite))
    {
        return (int32_t)CU_get_error();
    }
#endif/* #if 0 */

	SYSTEM_STRING_TEST_PRINT(("addSystemstringTests finished\n"));

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    error = CU_get_error();
#else /* CUNIT_USE_BASIC */
#ifdef USE_PLUGFS
    mkdir("/mnt/plugfs", 0777);

    x_partition_info.device.name = "";
    x_partition_info.device.length = 0;
    x_partition_info.type = XSTORE_FS_MHPLUGFS;
    memset(x_mount_point, 0, _POSIX_PATH_MAX);
    strncpy(x_mount_point,"/mnt/plugfs",strlen("/mnt/plugfs"));

    if (xstore_mount_partition(x_mount_point, &x_partition_info, 0, NULL ) < 0)
    {
        printf("(xstore_mount_partition failed\n");
        return(-1);
    }

    CU_set_output_filename("/mnt/plugfs/systemstring");
#endif /* USE_PLUGFS */
    CU_automated_run_tests();
    error = CU_list_tests_to_file();
#endif /* CUNIT_USE_BASIC */

	SYSTEM_STRING_TEST_PRINT(("CU_automated_run_tests finished\n"));

    CU_cleanup_registry();

	SYSTEM_STRING_TEST_PRINT(("CU_cleanup_registry finished\n"));
    return (int32_t)error;
}

SYSTEM_STATUS SYSTEMSTRING_GetVersionString(char *pStaticVersionString)
{
    memcpy(pStaticVersionString,"SYSTEM_STRING_1_0", 17);
    return ( SYSTEMSTRING_STATUS_OK );
}

