/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemconfig_test.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      :
*
******************************************************************************/
#include <string.h>
#include <stdint.h>
#include "stdbool.h"
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "Automated.h"
#include "mock_defs.h"

#define VERY_SHORT_BUFFER_LEN (1U)
#define SHORT_BUFFER_LEN (20U)
#define MEDIUM_BUFFER_LEN (100U)
#define LONG_BUFFER_LEN (500U)
#define VERY_LONG_BUFFER_LEN (600U)
#define UTF8_WORKING_BUFFER_LEN (5000U)

void SYSTEMCONFIG_test_simple_reads(void);
void SYSTEMCONFIG_test_complex_reads(void);
void SYSTEMCONFIG_test_escaped_strings(void);
void SYSTEMCONFIG_test_oddballs(void);
void SYSTEMCONFIG_test_more_cases(void);
void SYSTEMCONFIG_test_more_cases2(void);
void SYSTEMCONFIG_test_some_real_files(void);
void SYSTEMCONFIG_test_error_cases(void);
void SYSTEMCONFIG_test_interleaved_reads(void);

unsigned char utf8_working[ UTF8_WORKING_BUFFER_LEN ];

const unsigned char utf8_test1[] =
{
0x4eU,0x69U,0x63U,0x65U,0x72U,0x20U,0x74U,0x79U,0x70U,0x6fU,0x67U,0x72U,0x61U,0x70U,0x68U,
0x79U,0x20U,0x69U,0x6eU,0x20U,0x70U,0x6cU,0x61U,0x69U,0x6eU,0x20U,0x74U,0x65U,0x78U,0x74U,
0x20U,0x66U,0x69U,0x6cU,0x65U,0x73U,0x3aU,0x0aU,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x94U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,
0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x97U,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,
0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0xe2U,0x80U,0xa2U,0x20U,0xe2U,0x80U,0x98U,
0x73U,0x69U,0x6eU,0x67U,0x6cU,0x65U,0xe2U,0x80U,0x99U,0x20U,0x61U,0x6eU,0x64U,0x20U,0xe2U,
0x80U,0x9cU,0x64U,0x6fU,0x75U,0x62U,0x6cU,0x65U,0xe2U,0x80U,0x9dU,0x20U,0x71U,0x75U,0x6fU,
0x74U,0x65U,0x73U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,
0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,
0xe2U,0x80U,0xa2U,0x20U,0x43U,0x75U,0x72U,0x6cU,0x79U,0x20U,0x61U,0x70U,0x6fU,0x73U,0x74U,
0x72U,0x6fU,0x70U,0x68U,0x65U,0x73U,0x3aU,0x20U,0xe2U,0x80U,0x9cU,0x57U,0x65U,0xe2U,0x80U,
0x99U,0x76U,0x65U,0x20U,0x62U,0x65U,0x65U,0x6eU,0x20U,0x68U,0x65U,0x72U,0x65U,0xe2U,0x80U,
0x9dU,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,
0x95U,0x91U,0x20U,0x20U,0x20U,0xe2U,0x80U,0xa2U,0x20U,0x4cU,0x61U,0x74U,0x69U,0x6eU,0x2dU,
0x31U,0x20U,0x61U,0x70U,0x6fU,0x73U,0x74U,0x72U,0x6fU,0x70U,0x68U,0x65U,0x20U,0x61U,0x6eU,
0x64U,0x20U,0x61U,0x63U,0x63U,0x65U,0x6eU,0x74U,0x73U,0x3aU,0x20U,0x27U,0xc2U,0xb4U,0x60U,
0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,
0x95U,0x91U,0x20U,0x20U,0x20U,0xe2U,0x80U,0xa2U,0x20U,0xe2U,0x80U,0x9aU,0x64U,0x65U,0x75U,
0x74U,0x73U,0x63U,0x68U,0x65U,0xe2U,0x80U,0x98U,0x20U,0xe2U,0x80U,0x9eU,0x41U,0x6eU,0x66U,
0xc3U,0xbcU,0x68U,0x72U,0x75U,0x6eU,0x67U,0x73U,0x7aU,0x65U,0x69U,0x63U,0x68U,0x65U,0x6eU,
0xe2U,0x80U,0x9cU,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,
0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0xe2U,0x80U,
0xa2U,0x20U,0xe2U,0x80U,0xa0U,0x2cU,0x20U,0xe2U,0x80U,0xa1U,0x2cU,0x20U,0xe2U,0x80U,0xb0U,
0x2cU,0x20U,0xe2U,0x80U,0xa2U,0x2cU,0x20U,0x33U,0xe2U,0x80U,0x93U,0x34U,0x2cU,0x20U,0xe2U,
0x80U,0x94U,0x2cU,0x20U,0xe2U,0x88U,0x92U,0x35U,0x2fU,0x2bU,0x35U,0x2cU,0x20U,0xe2U,0x84U,
0xa2U,0x2cU,0x20U,0xe2U,0x80U,0xa6U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,
0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,
0xe2U,0x80U,0xa2U,0x20U,0x41U,0x53U,0x43U,0x49U,0x49U,0x20U,0x73U,0x61U,0x66U,0x65U,0x74U,
0x79U,0x20U,0x74U,0x65U,0x73U,0x74U,0x3aU,0x20U,0x31U,0x6cU,0x49U,0x7cU,0x2cU,0x20U,0x30U,
0x4fU,0x44U,0x2cU,0x20U,0x38U,0x42U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,
0x20U,0x20U,0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0xadU,
0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,
0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x95U,0xaeU,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,
0xe2U,0x95U,0x91U,0x20U,0x20U,0x20U,0xe2U,0x80U,0xa2U,0x20U,0x74U,0x68U,0x65U,0x20U,0x65U,
0x75U,0x72U,0x6fU,0x20U,0x73U,0x79U,0x6dU,0x62U,0x6fU,0x6cU,0x3aU,0x20U,0xe2U,0x94U,0x82U,
0x20U,0x31U,0x34U,0x2eU,0x39U,0x35U,0x20U,0xe2U,0x82U,0xacU,0x20U,0xe2U,0x94U,0x82U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,
0x95U,0x91U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0xb0U,0xe2U,0x94U,0x80U,
0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,
0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x94U,0x80U,0xe2U,0x95U,0xafU,0x20U,0x20U,0x20U,
0x20U,0x20U,0x20U,0x20U,0x20U,0x20U,0xe2U,0x95U,0x91U,0x0aU,0x20U,0x20U,0xe2U,0x95U,0x9aU,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,
0xe2U,0x95U,0x90U,0xe2U,0x95U,0x90U,0xe2U,0x95U,0x9dU,0x00U
};


const unsigned char utf8_test2[] =
{
0xd0U,0x97U,0xd0U,0xb0U,0xd1U,0x80U,0xd0U,0xb5U,0xd0U,0xb3U,0xd0U,0xb8U,0xd1U,0x81U,0xd1U,
0x82U,0xd1U,0x80U,0xd0U,0xb8U,0xd1U,0x80U,0xd1U,0x83U,0xd0U,0xb9U,0xd1U,0x82U,0xd0U,0xb5U,
0xd1U,0x81U,0xd1U,0x8cU,0x20U,0xd1U,0x81U,0xd0U,0xb5U,0xd0U,0xb9U,0xd1U,0x87U,0xd0U,0xb0U,
0xd1U,0x81U,0x20U,0xd0U,0xbdU,0xd0U,0xb0U,0x20U,0xd0U,0x94U,0xd0U,0xb5U,0xd1U,0x81U,0xd1U,
0x8fU,0xd1U,0x82U,0xd1U,0x83U,0xd1U,0x8eU,0x20U,0xd0U,0x9cU,0xd0U,0xb5U,0xd0U,0xb6U,0xd0U,
0xb4U,0xd1U,0x83U,0xd0U,0xbdU,0xd0U,0xb0U,0xd1U,0x80U,0xd0U,0xbeU,0xd0U,0xb4U,0xd0U,0xbdU,
0xd1U,0x83U,0xd1U,0x8eU,0x20U,0xd0U,0x9aU,0xd0U,0xbeU,0xd0U,0xbdU,0xd1U,0x84U,0xd0U,0xb5U,
0xd1U,0x80U,0xd0U,0xb5U,0xd0U,0xbdU,0xd1U,0x86U,0xd0U,0xb8U,0xd1U,0x8eU,0x20U,0xd0U,0xbfU,
0xd0U,0xbeU,0x0aU,0x20U,0x20U,0x55U,0x6eU,0x69U,0x63U,0x6fU,0x64U,0x65U,0x2cU,0x20U,0xd0U,
0xbaU,0xd0U,0xbeU,0xd1U,0x82U,0xd0U,0xbeU,0xd1U,0x80U,0xd0U,0xb0U,0xd1U,0x8fU,0x20U,0xd1U,
0x81U,0xd0U,0xbeU,0xd1U,0x81U,0xd1U,0x82U,0xd0U,0xbeU,0xd0U,0xb8U,0xd1U,0x82U,0xd1U,0x81U,
0xd1U,0x8fU,0x20U,0x31U,0x30U,0x2dU,0x31U,0x32U,0x20U,0xd0U,0xbcU,0xd0U,0xb0U,0xd1U,0x80U,
0xd1U,0x82U,0xd0U,0xb0U,0x20U,0x31U,0x39U,0x39U,0x37U,0x20U,0xd0U,0xb3U,0xd0U,0xbeU,0xd0U,
0xb4U,0xd0U,0xb0U,0x20U,0xd0U,0xb2U,0x20U,0xd0U,0x9cU,0xd0U,0xb0U,0xd0U,0xb9U,0xd0U,0xbdU,
0xd1U,0x86U,0xd0U,0xb5U,0x20U,0xd0U,0xb2U,0x20U,0xd0U,0x93U,0xd0U,0xb5U,0xd1U,0x80U,0xd0U,
0xbcU,0xd0U,0xb0U,0xd0U,0xbdU,0xd0U,0xb8U,0xd0U,0xb8U,0x2eU,0x0aU,0x20U,0x20U,0xd0U,0x9aU,
0xd0U,0xbeU,0xd0U,0xbdU,0xd1U,0x84U,0xd0U,0xb5U,0xd1U,0x80U,0xd0U,0xb5U,0xd0U,0xbdU,0xd1U,
0x86U,0xd0U,0xb8U,0xd1U,0x8fU,0x20U,0xd1U,0x81U,0xd0U,0xbeU,0xd0U,0xb1U,0xd0U,0xb5U,0xd1U,
0x80U,0xd0U,0xb5U,0xd1U,0x82U,0x20U,0xd1U,0x88U,0xd0U,0xb8U,0xd1U,0x80U,0xd0U,0xbeU,0xd0U,
0xbaU,0xd0U,0xb8U,0xd0U,0xb9U,0x20U,0xd0U,0xbaU,0xd1U,0x80U,0xd1U,0x83U,0xd0U,0xb3U,0x20U,
0xd1U,0x8dU,0xd0U,0xbaU,0xd1U,0x81U,0xd0U,0xbfU,0xd0U,0xb5U,0xd1U,0x80U,0xd1U,0x82U,0xd0U,
0xbeU,0xd0U,0xb2U,0x20U,0xd0U,0xbfU,0xd0U,0xbeU,0x20U,0x20U,0xd0U,0xb2U,0xd0U,0xbeU,0xd0U,
0xbfU,0xd1U,0x80U,0xd0U,0xbeU,0xd1U,0x81U,0xd0U,0xb0U,0xd0U,0xbcU,0x20U,0xd0U,0xb3U,0xd0U,
0xbbU,0xd0U,0xbeU,0xd0U,0xb1U,0xd0U,0xb0U,0xd0U,0xbbU,0xd1U,0x8cU,0xd0U,0xbdU,0xd0U,0xbeU,
0xd0U,0xb3U,0xd0U,0xbeU,0x0aU,0x20U,0x20U,0xd0U,0x98U,0xd0U,0xbdU,0xd1U,0x82U,0xd0U,0xb5U,
0xd1U,0x80U,0xd0U,0xbdU,0xd0U,0xb5U,0xd1U,0x82U,0xd0U,0xb0U,0x20U,0xd0U,0xb8U,0x20U,0x55U,
0x6eU,0x69U,0x63U,0x6fU,0x64U,0x65U,0x2cU,0x20U,0xd0U,0xbbU,0xd0U,0xbeU,0xd0U,0xbaU,0xd0U,
0xb0U,0xd0U,0xbbU,0xd0U,0xb8U,0xd0U,0xb7U,0xd0U,0xb0U,0xd1U,0x86U,0xd0U,0xb8U,0xd0U,0xb8U,
0x20U,0xd0U,0xb8U,0x20U,0xd0U,0xb8U,0xd0U,0xbdU,0xd1U,0x82U,0xd0U,0xb5U,0xd1U,0x80U,0xd0U,
0xbdU,0xd0U,0xb0U,0xd1U,0x86U,0xd0U,0xb8U,0xd0U,0xbeU,0xd0U,0xbdU,0xd0U,0xb0U,0xd0U,0xbbU,
0xd0U,0xb8U,0xd0U,0xb7U,0xd0U,0xb0U,0xd1U,0x86U,0xd0U,0xb8U,0xd0U,0xb8U,0x2cU,0x20U,0xd0U,
0xb2U,0xd0U,0xbeU,0xd0U,0xbfU,0xd0U,0xbbU,0xd0U,0xbeU,0xd1U,0x89U,0xd0U,0xb5U,0xd0U,0xbdU,
0xd0U,0xb8U,0xd1U,0x8eU,0x20U,0xd0U,0xb8U,0x0aU,0x20U,0x20U,0xd0U,0xbfU,0xd1U,0x80U,0xd0U,
0xb8U,0xd0U,0xbcU,0xd0U,0xb5U,0xd0U,0xbdU,0xd0U,0xb5U,0xd0U,0xbdU,0xd0U,0xb8U,0xd1U,0x8eU,
0x20U,0x55U,0x6eU,0x69U,0x63U,0x6fU,0x64U,0x65U,0x20U,0xd0U,0xb2U,0x20U,0xd1U,0x80U,0xd0U,
0xb0U,0xd0U,0xb7U,0xd0U,0xbbU,0xd0U,0xb8U,0xd1U,0x87U,0xd0U,0xbdU,0xd1U,0x8bU,0xd1U,0x85U,
0x20U,0xd0U,0xbeU,0xd0U,0xbfU,0xd0U,0xb5U,0xd1U,0x80U,0xd0U,0xb0U,0xd1U,0x86U,0xd0U,0xb8U,
0xd0U,0xbeU,0xd0U,0xbdU,0xd0U,0xbdU,0xd1U,0x8bU,0xd1U,0x85U,0x20U,0xd1U,0x81U,0xd0U,0xb8U,
0xd1U,0x81U,0xd1U,0x82U,0xd0U,0xb5U,0xd0U,0xbcU,0xd0U,0xb0U,0xd1U,0x85U,0x20U,0xd0U,0xb8U,
0x20U,0xd0U,0xbfU,0xd1U,0x80U,0xd0U,0xbeU,0xd0U,0xb3U,0xd1U,0x80U,0xd0U,0xb0U,0xd0U,0xbcU,
0xd0U,0xbcU,0xd0U,0xbdU,0xd1U,0x8bU,0xd1U,0x85U,0x0aU,0x20U,0x20U,0xd0U,0xbfU,0xd1U,0x80U,
0xd0U,0xb8U,0xd0U,0xbbU,0xd0U,0xbeU,0xd0U,0xb6U,0xd0U,0xb5U,0xd0U,0xbdU,0xd0U,0xb8U,0xd1U,
0x8fU,0xd1U,0x85U,0x2cU,0x20U,0xd1U,0x88U,0xd1U,0x80U,0xd0U,0xb8U,0xd1U,0x84U,0xd1U,0x82U,
0xd0U,0xb0U,0xd1U,0x85U,0x2cU,0x20U,0xd0U,0xb2U,0xd0U,0xb5U,0xd1U,0x80U,0xd1U,0x81U,0xd1U,
0x82U,0xd0U,0xbaU,0xd0U,0xb5U,0x20U,0xd0U,0xb8U,0x20U,0xd0U,0xbcU,0xd0U,0xbdU,0xd0U,0xbeU,
0xd0U,0xb3U,0xd0U,0xbeU,0xd1U,0x8fU,0xd0U,0xb7U,0xd1U,0x8bU,0xd1U,0x87U,0xd0U,0xbdU,0xd1U,
0x8bU,0xd1U,0x85U,0x20U,0xd0U,0xbaU,0xd0U,0xbeU,0xd0U,0xbcU,0xd0U,0xbfU,0xd1U,0x8cU,0xd1U,
0x8eU,0xd1U,0x82U,0xd0U,0xb5U,0xd1U,0x80U,0xd0U,0xbdU,0xd1U,0x8bU,0xd1U,0x85U,0x20U,0xd1U,
0x81U,0xd0U,0xb8U,0xd1U,0x81U,0xd1U,0x82U,0xd0U,0xb5U,0xd0U,0xbcU,0xd0U,0xb0U,0xd1U,0x85U,
0x2eU,0x00U
};

#define NUMBER_OF_TEST_RUNS (2)
int f_RunNumber = 0;

/*===========================================================================*/
/**
 * \brief Utility function to build and add a qualifed suite name
 *
 *
 */
/*===========================================================================*/
static CU_pSuite SYSTEMCONFIG_TEST_addSuite(const char* strName, CU_InitializeFunc pInit, CU_CleanupFunc pClean)
{
    CU_pSuite pSuite_use_cases_system_config = NULL;
    char newName[200];

    /* Build the suite name */
    sprintf(newName, "%s - Run %d", strName, f_RunNumber);
    pSuite_use_cases_system_config = CU_add_suite(newName, pInit, pClean);

    return pSuite_use_cases_system_config;
}

/*===========================================================================*/
/**
 * \brief SYSTEMCONFIG_test_simple_reads
 *  Tests simple reads of well-formed entries in a config file section,
 *  and some simple error cases
 *  TEST CMCF_P0039,  CMCF_N0040,  CMCF_N0041,  CMCF_P0042,
 *       CMCF_P0048,  CMCF_P0050,  CMCF_P0058,  CMCF_P0059,
 *       CMCF_P0067,  CMCF_P0068
 */
/*===========================================================================*/
void SYSTEMCONFIG_test_simple_reads(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE handle;
    SYSTEMCONFIG_HANDLE saved_handle;

    uint32_t uint_value;
    uint32_t buffer_length;
    char very_short_buffer[VERY_SHORT_BUFFER_LEN];
    char short_buffer[SHORT_BUFFER_LEN];
    char long_buffer[LONG_BUFFER_LEN];
    bool bool_value;

    /* Simple open */
    status = SYSTEMCONFIG_OpenFile ("test_ini_file.txt", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);

    /* Dummy get for record not in the file, to force complete read of config file, and hence
       parse and dump of complete file */
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section", "nint_key", &uint_value);

    /*-- Contents of config file entries being tested are annotated like this below --*/

    /*-- ; Comment in ini file --*/
    /*--  --*/
    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- ; Some simple valid entries.  --*/
    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- [section1] --*/

    /* Integer values */
    /*-- int_key=1 --*/
     status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "int_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(1U, uint_value);

    /*-- int_key_2 = 101 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "int_key_2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(101U, uint_value);

    /*-- int_key_3 =102 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "int_key_3", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(102U, uint_value);

    /*-- int_key_4= 123456 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "int_key_4", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(123456U, uint_value);

    /*-- hex_test_key_1= 0x1234567 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "hex_test_key_1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0x1234567U, uint_value);

    /*-- hex_test_key_2= 0x89abcdef --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "hex_test_key_2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0x89abcdef, uint_value);

    /*-- hex_test_key_3= 0xABCDEF --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "hex_test_key_3", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0xABCDEFU, uint_value);

    /* Several tests on same string, read into various sized buffers */
    /*-- string_key=abcd --*/
    buffer_length = VERY_SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section1", "string_key",
                                         &buffer_length, very_short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp ("a", very_short_buffer, (size_t) buffer_length));
    CU_ASSERT_EQUAL(1U, buffer_length);

    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section1", "string_key",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp("abcd", short_buffer, (size_t) buffer_length));
    CU_ASSERT_EQUAL(4U, buffer_length);

    /* Other strings */
    /*-- string_key_2 = bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb --*/
    /*-- string_key_3=diff_value  ; different value for same key. Don't choose this one --*/
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section1", "string_key_2",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp("bbbbbbbbbbbbbbbbbbbb", short_buffer, (size_t) buffer_length));
    CU_ASSERT_EQUAL(SHORT_BUFFER_LEN, buffer_length);

    buffer_length = LONG_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section1", "string_key_2",
                                         &buffer_length, long_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
                      long_buffer, (size_t) buffer_length));
    CU_ASSERT_EQUAL(87U, buffer_length);

    /*-- string_key_3="12345" --*/
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section1", "string_key_3",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp("12345", short_buffer, (size_t) buffer_length));
    CU_ASSERT_EQUAL(5U, buffer_length);

    /* Boolean values */
    /*-- bool_key1 = true --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key1", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

     /*-- bool_key2=false --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key2", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

     /*-- bool_key3 = TRUE --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key3", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

    /*-- bool_key_4 =      FALSE --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key_4", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

    /*-- bool_key_5 =  YES --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key_5", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

    /*-- bool_key_6=yes --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key_6", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

    /*-- bool_key_7 = NO --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key_7", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

    /*-- bool_key_8 = no --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key_8", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

    /* Simple close, but save handle first for devious reasons */
    saved_handle = handle;
    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
#if 0
    /* Try to close file already closed */
    status = SYSTEMCONFIG_CloseFile (saved_handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_CLOSE_FAILED, status);

    /* Try to read from a closed file */
    status = SYSTEMCONFIG_GetBooleanValue(saved_handle, "section1", "bool_key_7", &bool_value);
    CU_ASSERT_NOT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
#endif
    /* Open the file again and read a few values in a random order (rather than
       sequentially as the most of the other tests do for simplicity)*/
    status = SYSTEMCONFIG_OpenFile ("test_ini_file.txt", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);

     /*-- bool_key2=false --*/
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "bool_key2", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

     /*-- int_key_4= 123456 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "int_key_4", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(123456U, uint_value);

    /*-- string_key_3="12345" --*/
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section1", "string_key_3",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp("12345", short_buffer, (size_t) buffer_length));
    CU_ASSERT_EQUAL(5U, buffer_length);

    /* Now try to read some stuff that doesn't exist */

    /* The section exists, but not the key */
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section1", "junk", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "junk", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section1", "junk",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    /* The key exists, but not the section */
    status = SYSTEMCONFIG_GetBooleanValue(handle, "sect", "bool_key2", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    status = SYSTEMCONFIG_GetIntegerValue(handle, "sect", "int_key_4", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "sect", "string_key_3",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    /* The section exists, and the key exists, but not in that section */
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section2", "bool_key2", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    status = SYSTEMCONFIG_GetIntegerValue(handle, "section2", "int_key_4", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section2", "string_key_3",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    /* Neither the section nor the key exist */
    status = SYSTEMCONFIG_GetBooleanValue(handle, "section99", "xxx", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    status = SYSTEMCONFIG_GetIntegerValue(handle, "section99", "yyy", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section99", "zzz",
                                         &buffer_length, short_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    /* And close file again */
    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
}

/*===========================================================================*/
/**
 * \brief SYSTEMCONFIG_test_complex_reads
 *  Tests more complex reads of complex or incorrect/invalid data in a config
 *  file section
 *  TEST CMCF_P0069,CMCF_P0050
 */
/*===========================================================================*/
void SYSTEMCONFIG_test_complex_reads(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE handle;

    int int_value;
    uint32_t uint_value;
    uint32_t buffer_length;
    char medium_buffer[MEDIUM_BUFFER_LEN];
    char expected_result[MEDIUM_BUFFER_LEN];

    status = SYSTEMCONFIG_OpenFile ("test_ini_file.txt", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);

    /*-- Contents of config file entries being tested are annotated like this below --*/

    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- ; Some more complex entries --*/
    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- [new_section2] --*/
    /*-- int_key = 200 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "int_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(200U, uint_value);

    /*-- ;here is a comment within the section ... --*/
    /*-- ; ... this next two lines should be invalid --*/
    /*-- no_key_value --*/
    /*-- =20 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "no_key_value", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    /*-- big_int_key=23456789012345678 ; can be read, but not as this value! --*/
    /*--                               ; comment --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "big_int_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(1218900814U, uint_value);

    /*-- string_with_escapes="a\nb\n" --*/
    strcpy (expected_result, "a\nb\n");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_escapes",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, (size_t) buffer_length));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- ; a blank line --*/
    /*--  --*/
    /*-- string_with_stuff1="abc@~#][+=-_" --*/
    strcpy (expected_result, "abc@~#][+=-_");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff1",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_with_stuff2     = "abcd " --*/
    strcpy (expected_result, "abcd ");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff2",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_with_stuff3     = " abcd "  --*/
    strcpy (expected_result, " abcd ");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff3",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_with_stuff4=a123_*&^$! --*/
    strcpy (expected_result, "a123_*&^$!");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff4",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_with_stuff5=?????     ; this ends with tabs --*/
    strcpy (expected_result, "?????");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff5",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_with_stuff6="abc;def" --*/
    strcpy (expected_result, "abc;def");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff6",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_with_stuff8 = "TRUE" --*/
    strcpy (expected_result, "TRUE");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff8",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_with_stuff9 = "1234567890" --*/
    strcpy (expected_result, "1234567890");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_stuff9",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- inline_comment = 201 ; here's the comment --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "inline_comment", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(201U, uint_value);

    /*-- string_with_comment=def;comment here --*/
    strcpy (expected_result, "def");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "string_with_comment",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- key_with_tabs  =   202 --*/
    /*--  --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "inline_comment", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(201U, uint_value);

    /*-- integer_with_stuff1=1ab            ; Currently invalid, even as a string --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "integer_with_stuff1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);

    /*-- integer_with_stuff2="1ab"          ; valid as a string --*/
    strcpy (expected_result, "1ab");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "integer_with_stuff2",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- integer_with_stuff3=1w --*/
    /*--  --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "integer_with_stuff3", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);

    /*-- negative_integer = -234 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "negative_integer", (uint32_t *) &int_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(-234, int_value);

    /*-- big_negative_integer_1 = -99999999 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "big_negative_integer_1", (uint32_t *)  &int_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(-99999999, int_value);

    /*-- too_big_negative_integer =  -9999999999 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "too_big_negative_integer",
                                          (uint32_t *) &int_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(-1410065407, int_value);

    /*-- max_32bit_integer = 4294967295 --*/
     status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "max_32bit_integer", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0xFFFFFFFF, uint_value);

    /*-- max_positive_integer = 2147483647 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "max_positive_integer", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(2147483647U, uint_value);

    /*-- max_negative_integer = -2147483648 --*/
    /*--  --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "max_negative_integer", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(uint_value, 0x80000000);

    /*-- hex_int1 = 0x123456 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0x123456U, uint_value);

    /*-- hex_int2=0xabc --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0xabcU, uint_value);

    /*-- hex_int3  =  0xfdecba   ; this one has tab separators --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int3", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0xfdecbaU, uint_value);

    /*-- hex_int4=0x7fffffff --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int4", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0x7fffffffU, uint_value);

    /*-- hex_int5=0xffffffff --*/
     status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int5", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0xffffffff, uint_value);

    /*-- hex_int6=0x80000000 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int6", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0x80000000, uint_value);

    /*-- hex_int7=0x1a2b3c4d --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int7", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0x1a2b3c4dU, uint_value);

    /*-- hex_int8=0xABCDEF00 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int8", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0xABCDEF00, uint_value);

    /*-- hex_int9=0x0000fe91     ; Tabs up to comment delimiter, leading zeros --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int9", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0x0000fe91U, uint_value);

    /*-- hex_int10 = 0xaabbccddee ; too long, not invalid, but not this value either! --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "new_section2", "hex_int10", (uint32_t *) &int_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(-1144201746, int_value);

    /*-- hex_string="0x123456" ; reads as a string, not integer --*/
    strcpy (expected_result, "0x123456");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "hex_string",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- ; These strings have UTF-8 characters in them --*/
    /*-- utf8_string_1=é ; This is 0xC3 0xA9 in UTF-8 --*/
    expected_result [0] = (char) 0xC3;
    expected_result [1] = (char) 0xA9;
    expected_result [2] = '\0';
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "utf8_string_1",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- utf8_string_2="cëõ" ; This is 0xC4 0x89 0xC3 0xAB 0xC3 0xb5 in UTF-8 --*/
    expected_result [0] = (char) 0xC4;
    expected_result [1] = (char) 0x89;
    expected_result [2] = (char) 0xC3;
    expected_result [3] = (char) 0xab;
    expected_result [4] = (char) 0xC3;
    expected_result [5] = (char) 0xb5;
    expected_result [6] = '\0';
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "new_section2", "utf8_string_2",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /* All done in this section. Close the file */
    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
}

/*===========================================================================*/
/**
 * \brief SYSTEMCONFIG_test_escaped_strings
 *  Tests various escaped string values
 *  TEST CMCF_P0069,CMCF_P0070, CMCF_P0071
 */
/*===========================================================================*/
void SYSTEMCONFIG_test_escaped_strings(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE handle;

    uint32_t buffer_length;
    char medium_buffer[MEDIUM_BUFFER_LEN];
    char expected_result[MEDIUM_BUFFER_LEN];

    status = SYSTEMCONFIG_OpenFile ("test_ini_file.txt", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);

    /*-- Contents of config file entries being tested are annotated like this below --*/

    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- ; escaped strings --*/
    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- [section_escaped_strings] --*/

    /*-- ; Some escaped strings (catch them quick and return them home!) --*/

    /*-- escaped_string_1="\awxyz" --*/
    strcpy (expected_result, "\awxyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_1",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_2="w\bxyz" --*/
    strcpy (expected_result, "w\bxyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_2",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_3="wxy\fz" --*/
    strcpy (expected_result, "wxy\fz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_3",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_4="wxyz\r" --*/
    strcpy (expected_result, "wxyz\r");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_4",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_5="\twxyz" --*/
    strcpy (expected_result, "\twxyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_5",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_6="w\vxyz" --*/
    strcpy (expected_result, "w\vxyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_6",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_7="wxy\'z" --*/
    strcpy (expected_result, "wxy\'z");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_7",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_8="wxyz\"" --*/
    strcpy (expected_result, "wxyz\"");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_8",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_9="\?wxyz" --*/
    strcpy (expected_result, "\?wxyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_9",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_10="wx\r\fyz" ;  --*/
    strcpy (expected_result, "wx\r\fyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_10",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_11="wx\f\ryz" ;  --*/
    strcpy (expected_result, "wx\f\ryz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_11",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_12="wx\fy\rz" ; --*/
    strcpy (expected_result, "wx\fy\rz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_12",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_13="wx\f\r\r\fyz" ; --*/
    strcpy (expected_result, "wx\f\r\r\fyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_13",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_14="wx\"\"yz" --*/
    strcpy (expected_result, "wx\"\"yz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_14",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_15="wx\fy\rz" ; --*/
    strcpy (expected_result, "wx\fy\rz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_15",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_16="wx\f\r\ryz" ; --*/
    strcpy (expected_result, "wx\f\r\ryz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_16",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- escaped_string_17="wx\r\r\fz" ; --*/
    strcpy (expected_result, "wx\r\r\fz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_escaped_strings",
                                         "escaped_string_17",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);
    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
}


/*===========================================================================*/
/**
 * \brief SYSTEMCONFIG_test_oddballs
 *  Tests various oddball accesses,
 *  including various instances of invalid syntax.
 *  TEST CMCF_N0072,CMCF_N0060,CMCF_N0061,CMCF_N0062,
 *  CMCF_N0063, CMCF_N0064, CMCF_N0065, CMCF_N0066,
 *  CMCF_N0051, CMCF_N0052, CMCF_N0053, CMCF_N0054,
 *  CMCF_N0055, CMCF_N0056, CMCF_N0057, CMCF_N0044,
 *  CMCF_N0045, CMCF_N0046, CMCF_N0047
 */
/*===========================================================================*/
void SYSTEMCONFIG_test_oddballs(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE handle;

    uint32_t uint_value;
    bool bool_value;
    uint32_t buffer_length;
    char medium_buffer[MEDIUM_BUFFER_LEN];
    char expected_result[MEDIUM_BUFFER_LEN];

    status = SYSTEMCONFIG_OpenFile ("test_ini_file.txt", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);

    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- ; various valid/invalid combinations --*/
    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/

    /*-- ; valid section, with some invalid keys, mixed with valid --*/
    /*-- [section3] --*/

    /*-- int key = 300 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "int key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_INVALID, status);

    /*-- string key= abcd --*/
    buffer_length = MEDIUM_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section3",
                                         "string key",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_INVALID, status);

    /*-- ; Next entry is an invalid value --*/
    /*-- invalid_syntax = = 301 --*/
    /* Try this as all three supported data types, integer and boolean won't work,
       but reading it as a string will return "=" */
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "invalid_syntax", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);
    status = SYSTEMCONFIG_GetBooleanValue (handle, "section3", "invalid_syntax", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section3", "invalid_syntax",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);

    /*-- valid_key_1=302 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "valid_key_1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(302U, uint_value);

    /*-- invalid_key= --*/
    /* Try this as all three supported data types */
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "invalid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section3", "invalid_key",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);
    status = SYSTEMCONFIG_GetBooleanValue (handle, "section3", "invalid_key", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);

    /*-- +not_valid_either=304 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "+not_valid_either", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_INVALID, status);

    /*-- neither_is_*_this=305 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "+neither_is_*_this", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_INVALID, status);

    /*-- or_this_\n=306 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "or_this_\n", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_INVALID, status);

    /*-- valid_key_2=307 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section3", "valid_key_2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(307U, uint_value);

    /*-- [empty_section] --*/
    /* Try a couple of devious reads here, namely the next valid key (in the next section)
       and the last valid key (from the previous section)*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "empty_section", "valid_key_2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    status = SYSTEMCONFIG_GetIntegerValue(handle, "empty_section", "key_in_section_1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, status);

    /*-- [section1];again --*/

    /*-- key_in_section_1=1999   ; this should be read as normal --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section1", "key_in_section_1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(1999U, uint_value);


    /*-- [duplicated_section] --*/
    /*-- key1=400 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "duplicated_section", "key1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(400U, uint_value);

    /*-- key2=401 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "duplicated_section", "key2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(401U, uint_value);

    /*-- [duplicated_section] ; values in previous section should be found, not these --*/

    /*-- key1=500 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "duplicated_section", "key1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(400U, uint_value);

    /*-- key2=501 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "duplicated_section", "key2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(401U, uint_value);

    /*--  [section_not_first_char] --*/

    /*-- valid_String="1xyz" --*/
    strcpy (expected_result, "1xyz");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "section_not_first_char",
                                         "valid_String",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- ; all valid --*/

    /*-- [MiXeD_cAsE_SeCtIoN] --*/

    /*-- MiXeD_cAsE_KeY=AbAbAb --*/
    strcpy (expected_result, "AbAbAb");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "MiXeD_cAsE_SeCtIoN",
                                         "MiXeD_cAsE_KeY",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- valid_key=MiXeD_CaSE  --*/
    strcpy (expected_result, "MiXeD_CaSE");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "MiXeD_cAsE_SeCtIoN",
                                         "valid_key",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- ; invalid section name (contains space) --*/

    /*-- [invalid section name] --*/

    /*-- valid_key=600   ; should not be able to read this key --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "invalid section name", "valid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_INVALID, status);

    /*-- ; invalid section name (no terminator) --*/

    /*-- [missing_terminator --*/

    /*-- valid_key=700 ; should not be able to read this key --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "missing_terminator", "valid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    /*-- ; invalid section name (no start delimiter) --*/

    /*-- missing_start] --*/

    /*-- valid_key=800 ; should not be able to read this key --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "missing_start", "valid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    /*-- valid_key=850 ; should be able to read this key even though there is a mistake --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section_name_with_chars_after", "valid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(850U, uint_value);

    /*-- [another_valid_section_0] --*/

    /*-- valid_key=900 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "another_valid_section_0", "valid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(900U, uint_value);

    /*-- unterminated_string = "go for it --*/
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "another_valid_section_0",
                                         "unterminated_string",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_KEY_VALUE_INVALID, status);

    /*-- another_valid_key=901 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "another_valid_section_0", "valid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(900U, uint_value);

    /*-- ; invalid section name (section start not at start) --*/

    /*-- bad[section] --*/

    /*-- valid_key=1000 ; should not be able to read this key --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "section", "valid_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND, status);

    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
#if 0
    /* Close file already closed */
    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_CLOSE_FAILED, status);
#endif

}

/*===========================================================================*/
/**
 * \brief SYSTEMCONFIG_test_more_cases
 *  Tests some other combinations (picked up bo using Rational PureCoverage,
 *  since you ask!)
 */
/*===========================================================================*/
void SYSTEMCONFIG_test_more_cases(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE handle;

    int int_value;
    uint32_t uint_value;
    bool bool_value;
    uint32_t buffer_length;
    char medium_buffer[MEDIUM_BUFFER_LEN];
    char very_long_buffer[VERY_LONG_BUFFER_LEN];
    char expected_result[VERY_LONG_BUFFER_LEN + 1U];

    status = SYSTEMCONFIG_OpenFile ("test_ini_file.txt", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);

    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- ; more pathological combinations --*/
    /*-- ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; --*/
    /*-- ; how about a blank section? --*/
    /*-- [] --*/
    /*-- dont_care_key = 999 --*/

    /*-- # Alternative comment character --*/
    /*-- [4section]#this section starts with a digit --*/
    /*-- int_key_1=000123 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "4section", "int_key_1", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(123U, uint_value);

    /*-- int_key_2=0 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "4section", "int_key_2", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0U, uint_value);

    /*-- #this key definition has a trailing space --*/
    /*-- int_key_3=0 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "4section", "int_key_3", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0U, uint_value);

    /*-- int_key_4=-0999 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "4section", "int_key_4", (uint32_t *) &int_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(-999, int_value);

    /*-- int_key_5=0X123456 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "4section", "int_key_5", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0X123456U, uint_value);

    /*-- 6_int_key=99 --*/
    status = SYSTEMCONFIG_GetIntegerValue(handle, "4section", "6_int_key", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(99U, uint_value);

    /*-- # a few keys with trailing spaces at the end ...  --*/
    /*-- bool_key_1=TRUE  --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_1", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

    /*-- bool_key_2=FALSE  --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_2", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

    /*-- bool_key_3=true  --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_3", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

    /*-- bool_key_4=false  --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_4", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

    /*-- bool_key_5=yes  --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_5", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

    /*-- bool_key_6=no  --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_6", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

    /*-- #and a couple with comments at the end --*/
    /*-- bool_key_7=YES;;; --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_7", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(true, bool_value);

    /*-- bool_key_8=NO#### --*/
    status = SYSTEMCONFIG_GetBooleanValue (handle, "4section", "bool_key_8", &bool_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(false, bool_value);

    /*-- string_key_1 =  "" --*/
    strcpy (expected_result, "");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "4section", "string_key_1",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- string_key_2=  xxx;and run striaght into a comment --*/
    strcpy (expected_result, "xxx");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "4section", "string_key_2",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- ; this next key should be 600 characters long! --*/
    /*-- long_string_key="1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij
                          1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij
                          1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij
                          1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij
                          1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij" --*/
    buffer_length = VERY_LONG_BUFFER_LEN;
    strcpy(expected_result, "1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij"
                            "1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij"
                            "1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij"
                            "1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij"
                            "1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij1234567890abcdefghij");
    status = SYSTEMCONFIG_GetStringValue(handle, "4section", "long_string_key",
                                         &buffer_length, very_long_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, very_long_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    /*-- ; UTF8 Test 1 --*/
    buffer_length = UTF8_WORKING_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "4section", "utf8_test1",
                                         &buffer_length, (char*)utf8_working);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp((char*)utf8_test1, (char*)utf8_working, strlen((char*)utf8_test1)));
    CU_ASSERT_EQUAL(strlen((char*)utf8_working), buffer_length);

    /*-- ; UTF8 Test 2 --*/
    buffer_length = UTF8_WORKING_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "4section", "utf8_test2",
                                         &buffer_length, (char*)utf8_working);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp((char*)utf8_test2, (char*)utf8_working, strlen((char*)utf8_test2)));
    CU_ASSERT_EQUAL(strlen((char*)utf8_working), buffer_length);

    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
}

/*===========================================================================*/
/**
 * \brief SYSTEMCONFIG_test_more_cases2
 */
/*===========================================================================*/
void SYSTEMCONFIG_test_more_cases2(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE handle;

    uint32_t uint_value;

    status = SYSTEMCONFIG_OpenFile ("categories.conf1", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);


    status = SYSTEMCONFIG_GetIntegerValue(handle, "Entry10", "id", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(13U, uint_value);


    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
}

/*===========================================================================*/
/**
 * \brief SYSTEMCONFIG_test_some_real_files
 *  Tests some other combinations (picked up bo using Rational PureCoverage,
 *  since you ask!)
 */
/*===========================================================================*/
void SYSTEMCONFIG_test_some_real_files(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE handle;

    uint32_t uint_value;
    uint32_t buffer_length;
    char medium_buffer[MEDIUM_BUFFER_LEN];
    char expected_result[VERY_LONG_BUFFER_LEN];

    status = SYSTEMCONFIG_OpenFile ("aem.conf", &handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);

    status = SYSTEMCONFIG_GetIntegerValue(handle, "AEM_CONFIG", "max_no_of_apps", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(5U, uint_value);

    status = SYSTEMCONFIG_GetIntegerValue(handle, "AEM_CONFIG", "max_no_of_engines", &uint_value);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(2U, uint_value);

    strcpy (expected_result, "test.mck");
    buffer_length = SHORT_BUFFER_LEN;
    status = SYSTEMCONFIG_GetStringValue(handle, "AEM_CONFIG", "default_uri",
                                         &buffer_length, medium_buffer);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
    CU_ASSERT_EQUAL(0, strncmp(expected_result, medium_buffer, strlen(expected_result)));
    CU_ASSERT_EQUAL(strlen(expected_result), buffer_length);

    status = SYSTEMCONFIG_CloseFile (handle);
    CU_ASSERT_EQUAL(SYSTEMCONFIG_STATUS_OK, status);
}


/*===========================================================================*/
/**
 * \brief systemconfig_test_main
 *        Kicks off the CUnit tests..
 */
/*===========================================================================*/
int systemconfig_test_main()
{
  CU_pSuite pSuite_use_cases_system_config = NULL;

#ifdef NDS_PLATFORM_PHI_STM_ST20_OS20_GNS_01
  {
    XStorePartitionInfo x_partition_info;
    XStoreMountPoint    x_mount_point;

    mkdir("/mnt", 0777);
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
    CU_set_output_filename("/mnt/plugfs/SystemConfigTests.xml");
  }
#endif

  if (CUE_SUCCESS != CU_initialize_registry())
  {
    return (int) CU_get_error();
  }

  for (f_RunNumber = 0; f_RunNumber < NUMBER_OF_TEST_RUNS; f_RunNumber++)
  {

      pSuite_use_cases_system_config = SYSTEMCONFIG_TEST_addSuite("Initialise", NULL, NULL);
      if (NULL == pSuite_use_cases_system_config)
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }


      /* Single file tests */
      pSuite_use_cases_system_config = SYSTEMCONFIG_TEST_addSuite("Single file SYSTEMCONFIG tests", NULL, NULL);
      if (NULL == pSuite_use_cases_system_config)
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }

      if (NULL == CU_add_test(pSuite_use_cases_system_config, "Simple reads", SYSTEMCONFIG_test_simple_reads))
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }

      if (NULL == CU_add_test(pSuite_use_cases_system_config, "Oddball reads", SYSTEMCONFIG_test_complex_reads))
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }

      if (NULL == CU_add_test(pSuite_use_cases_system_config, "Escaped strings", SYSTEMCONFIG_test_escaped_strings))
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }

      if (NULL == CU_add_test(pSuite_use_cases_system_config, "Oddballs", SYSTEMCONFIG_test_oddballs))
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }
      /* Somehow, the following test seems to break the 5100 */
    #ifndef NDS_PLATFORM_PHI_STM_ST20_OS20_GNS_01
      if (NULL == CU_add_test(pSuite_use_cases_system_config, "More test cases", SYSTEMCONFIG_test_more_cases))
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }
    #endif


      if (NULL == CU_add_test(pSuite_use_cases_system_config, "Even more test cases", SYSTEMCONFIG_test_more_cases2))
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }

      if (NULL == CU_add_test(pSuite_use_cases_system_config, "Real config files", SYSTEMCONFIG_test_some_real_files))
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }

      /* Multiple file tests */
      pSuite_use_cases_system_config = SYSTEMCONFIG_TEST_addSuite("Multiple file SYSTEMCONFIG tests", NULL, NULL);
      if (NULL == pSuite_use_cases_system_config)
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }
      pSuite_use_cases_system_config = SYSTEMCONFIG_TEST_addSuite("Terminate", NULL, NULL);
      if (NULL == pSuite_use_cases_system_config)
      {
        CU_cleanup_registry();
        return (int) CU_get_error();
      }

  }
#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    CU_cleanup_registry();
#else /* CUNIT_USE_BASIC */

  /* Run all tests using the CUnit Basic interface */
  CU_automated_run_tests();
  (void) CU_list_tests_to_file();
  CU_cleanup_registry();
#endif

  return (int) CU_get_error();
}

