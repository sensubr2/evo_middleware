/*****************************************************************************
*  Copyright (c) 1992, Jean J. Labrosse, Plantation, FL, All Rights Reserved
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited
*  and may not be used except in accordance with the terms of the licence that you
*  have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited shall be an
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name         :   HR16
*  Task/Module Name     :   ucos2posix
*  File Name            :   ucos_platform_cfg.h
*  Author               :   Karthim S - SHIM Support
*  Creation Date        :   10 March 2011
*
*  Description          :   Ucos priority to posix priority for ST platforms
*
******************************************************************************/

#ifndef __UCOS_PLATFORM_H__
#define __UCOS_PLATFORM_H__

#include "ucos_cfg.h"

/*
 ******************************************************************************
 *                     MAPPING uC/OS PRIORITY TO POSIX PRIORITY
 *
 * Note: This is a tunable table that maps the 256 uC/OS tasks onto
 * POSIX threads
 ******************************************************************************
 */
 
#define UCOS_CONFIG_PRIORITY_MODEL_TABLE
const int OSPrioTbl[OS_MAX_TASKS] = {
    82, 81, 81, 81, 81, 81, 81, 81, 81, 81, 81, 81, 81, 81, 81, 80, /* Task 000 - 015 */
    79, 78, 77, 76, 75, 74, 74, 74, 74, 73, 72, 71, 70, 69, 69, 68, /* Task 016 - 031 */
    68, 68, 68, 68, 68, 68, 67, 66, 66, 65, 64, 64, 63, 63, 62, 62, /* Task 032 - 047 */
    61, 60, 60, 60, 60, 59, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, /* Task 048 - 063 */
    58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, /* Task 064 - 079 */
    58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 57, 56, 56, 56, /* Task 080 - 095 */
    56, 56, 56, 56, 56, 56, 56, 56, 56, 56, 55, 55, 55, 55, 55, 55, /* Task 096 - 111 */
    55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 55, 54, 54, /* Task 112 - 127 */
    54, 54, 53, 53, 52, 52, 52, 51, 50, 49, 49, 48, 48, 47, 47, 47, /* Task 128 - 143 */
    47, 47, 46, 46, 46, 46, 46, 46, 45, 45, 45, 45, 45, 45, 44, 44, /* Task 144 - 159 */
    44, 43, 42, 42, 41, 41, 40, 39, 39, 39, 39, 39, 39, 39, 37, 37, /* Task 160 - 175 */
    37, 37, 37, 37, 37, 37, 36, 35, 35, 35, 35, 35, 35, 35, 35, 35, /* Task 176 - 191 */
    35, 35, 35, 31, 30, 29, 29, 29, 29, 28, 28, 27, 27, 27, 27, 26, /* Task 192 - 207 */
    26, 26, 26, 25, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 23, /* Task 208 - 223 */
    23, 22, 22, 21, 21, 20, 19, 19, 19, 19, 19, 18, 18, 22, 18, 17, /* Task 224 - 239 ULive02398058: Changing Linux priority for Task 237 - Webkit to Match its original priority when UCOS Priority was 226*/
    17, 16,  7,  6,  6,  6,  6,  5,  5,  5,  4,  4,  4,  3,  2,  2  /* Task 240 - 255 */
};
#endif

