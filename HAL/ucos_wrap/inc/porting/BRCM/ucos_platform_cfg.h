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
*  Description          :   Ucos priority to posix priority for BRCM platforms
*
******************************************************************************/
/*CQ=>ULive01267643 - STBS ucos priority table updated within 0 to 31 v1.53*/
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
#ifndef STBS
const int OSPrioTbl[OS_MAX_TASKS] = {
    98, 97, 97, 97, 97, 97, 95, 95, 95, 95, 95, 95, 95, 95, 95, 94, /* Task 000 - 015 */
    93, 92, 91, 90, 89, 88, 88, 87, 87, 86, 85, 84, 83, 82, 81, 80, /* Task 016 - 031 */
    80, 80, 79, 79, 79, 79, 78, 77, 76, 75, 74, 73, 72, 71, 70, 69, /* Task 032 - 047 */
    68, 67, 67, 66, 66, 65, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, /* Task 048 - 063 */
    64, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, /* Task 064 - 079 */
    62, 62, 62, 62, 62, 62, 62, 62, 62, 61, 61, 60, 60, 59, 59, 59, /* Task 080 - 095 */
    59, 59, 59, 59, 59, 59, 59, 59, 59, 59, 57, 57, 57, 57, 57, 57, /* Task 096 - 111 */
    57, 57, 57, 57, 57, 57, 57, 57, 57, 57, 57, 57, 56, 56, 55, 55, /* Task 112 - 127 */
    55, 54, 54, 54, 53, 53, 53, 52, 51, 50, 50, 49, 49, 48, 48, 47, /* Task 128 - 143 */
    47, 47, 46, 46, 46, 46, 46, 46, 45, 45, 45, 45, 45, 45, 44, 44, /* Task 144 - 159 */
    44, 43, 42, 42, 41, 41, 40, 39, 39, 39, 39, 39, 39, 39, 37, 37, /* Task 160 - 175 */
    37, 37, 37, 37, 37, 37, 36, 35, 34, 33, 33, 33, 33, 33, 31, 31, /* Task 176 - 191 */
    31, 31, 31, 31, 30, 30, 29, 29, 29, 28, 27, 26, 26, 26, 26, 25, /* Task 192 - 207 */
    25, 25, 25, 24, 23, 23, 23, 23, 23, 21, 21, 21, 21, 21, 21, 20, /* Task 208 - 223 */
    20, 19, 19, 18, 17, 16, 15, 15, 14, 14, 14, 13, 13, 19, 12, 11, /* Task 224 - 239 ULive02398058:Changing Linux priority for Task 237 - Webkit to Match its original priority when UCOS Priority was 226*/
    11, 10,  9,  8,  7,  7,  6,  5,  5,  5,  4,  4,  4,  3,  2,  0  /* Task 240 - 255 */
};

#else

const int OSPrioTbl[OS_MAX_TASKS] = {
    31, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, /* Task 000 - 015 */
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, /* Task 016 - 031 */
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, /* Task 032 - 047 */
    29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, /* Task 048 - 063 */
    29, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, /* Task 064 - 079 */
    28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, /* Task 080 - 095 */
    28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 27, 27, 27, 27, 27, 27, /* Task 096 - 111 */
    27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, /* Task 112 - 127 */
    27, 26, 26, 26, 25, 25, 25, 24, 23, 22, 22, 21, 21, 21, 21, 21, /* Task 128 - 143 */
    21, 21, 20, 20, 20, 20, 20, 20, 19, 19, 19, 19, 19, 19, 18, 18, /* Task 144 - 159 */
    18, 18, 18, 18, 17, 17, 16, 16, 16, 16, 16, 16, 16, 16, 15, 15, /* Task 160 - 175 */
    15, 15, 15, 15, 15, 15, 15, 14, 14, 13, 13, 13, 13, 13, 13, 13, /* Task 176 - 191 */
    13, 13, 13, 13, 13, 13, 12, 12, 12, 12, 11, 10, 10, 10, 10,  9, /* Task 192 - 207 */
     9,  9,  9,  8,  7,  7,  7,  7,  7,  6,  6,  6,  6,  6,  6, 6, /* Task 208 - 223 */
    6,  5,  5,  4,  4,  3,  3,  3, 3, 3, 3, 3, 3, 3, 3, 3, /* Task 224 - 239 */
    3, 3,  3,  3,  3,  3,  3,  2,  2,  2,  2,  2,  2,  2,  1,  0  /* Task 240 - 255 */
};

#endif

#endif
