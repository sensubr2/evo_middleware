/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied.
==============================================================================
=
=  Project Name :       NSK2
=  File Name:           nskmtyps.h
=  Author:              Michael Burns
=  Creation Date:       2 Nov 2009
=
=  Description:         This file defines global constants and types.           
=
============================================================================*/

#ifndef H_NSKMTYPS
#define H_NSKMTYPS

#ifndef NSKM_STATUS_OK
#define NSKM_STATUS_OK  0U
#endif

#define NSKM_TRUE   ((NSKM_BOOLEAN)1U)
#define NSKM_FALSE  ((NSKM_BOOLEAN)0U)

#define DO_FOREVER   for (;;)

/**************************************************/
/* General bitmap definitions for 32-bit register */
/**************************************************/

#define BYTE_BIT_7_MASK     0x80UL
#define BYTE_BIT_6_MASK     0x40UL
#define BYTE_BIT_5_MASK     0x20UL
#define BYTE_BIT_4_MASK     0x10UL
#define BYTE_BIT_3_MASK     0x08UL
#define BYTE_BIT_2_MASK     0x04UL
#define BYTE_BIT_1_MASK     0x02UL
#define BYTE_BIT_0_MASK     0x01UL

#define BYTE_2_BIT_7_OFFSET   23U
#define BYTE_2_BIT_6_OFFSET   22U
#define BYTE_2_BIT_5_OFFSET   21U
#define BYTE_2_BIT_4_OFFSET   20U
#define BYTE_2_BIT_3_OFFSET   19U
#define BYTE_2_BIT_2_OFFSET   18U
#define BYTE_2_BIT_1_OFFSET   17U
#define BYTE_2_BIT_0_OFFSET   16U
#define BYTE_1_BIT_7_OFFSET   15U
#define BYTE_1_BIT_6_OFFSET   14U
#define BYTE_1_BIT_5_OFFSET   13U
#define BYTE_1_BIT_4_OFFSET   12U
#define BYTE_1_BIT_3_OFFSET   11U
#define BYTE_1_BIT_2_OFFSET   10U
#define BYTE_1_BIT_1_OFFSET   9U
#define BYTE_1_BIT_0_OFFSET   8U
#define BYTE_0_BIT_7_OFFSET   7U
#define BYTE_0_BIT_6_OFFSET   6U
#define BYTE_0_BIT_5_OFFSET   5U
#define BYTE_0_BIT_4_OFFSET   4U
#define BYTE_0_BIT_3_OFFSET   3U
#define BYTE_0_BIT_2_OFFSET   2U
#define BYTE_0_BIT_1_OFFSET   1U
#define BYTE_0_BIT_0_OFFSET   0U

#define BYTE_ONE_BIT_MASK   0x01UL
#define BYTE_TWO_BIT_MASK   0x03UL
#define BYTE_THREE_BIT_MASK 0x07UL
#define BYTE_FOUR_BIT_MASK  0x0FUL
#define BYTE_FIVE_BIT_MASK  0x1FUL
#define BYTE_SIX_BIT_MASK   0x2FUL
#define BYTE_SEVEN_BIT_MASK 0x7FUL
#define BYTE_MASK           0xFFUL

/*************************/
/* Data type definitions */
/*************************/

typedef unsigned int NSKM_BOOLEAN;

#endif /* #ifndef H_NSKMTYPS */
