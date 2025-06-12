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

#ifndef VGC_IN_OUT_H_
#define VGC_IN_OUT_H_
/**
*
* @author Rabinovich Julia
* @date 30/06/2009
* @version 5.0.0
*
* @file vgc_in.h
* @brief VideoGuard Client Parameter Type Macro Definitions (Part 1)
*
* This file contains the function parameter type macro definition for all VideoGuard Client Interfaces
*/

#ifdef IN
#define OLD_VALUE_OF_IN IN
#undef IN
#endif

#ifdef OUT
#define OLD_VALUE_OF_OUT OUT
#undef OUT
#endif

#ifdef IN_OUT
#define OLD_VALUE_OF_IN_OUT IN_OUT
#undef IN_OUT
#endif

#ifdef IN_ARRAY
#define OLD_VALUE_OF_IN_ARRAY IN_ARRAY
#undef IN_ARRAY
#endif

#ifdef OUT_ARRAY
#define OLD_VALUE_OF_OUT_ARRAY OUT_ARRAY
#undef OUT_ARRAY
#endif

#ifdef IN_OUT_ARRAY
#define OLD_VALUE_OF_IN_OUT_ARRAY IN_OUT_ARRAY
#undef IN_OUT_ARRAY
#endif

/** @addtogroup VGC_COMMON VGC Common Definitions
 *  @{
*/
/**
 * @defgroup VGC_PRM Parameter Types
 * @{
 */

#define IN            /*!< @brief In parameter */
#define OUT           /*!< @brief Out parameter */
#define IN_OUT        /*!< @brief In/Out parameter */
#define IN_ARRAY      /*!< @brief In array parameter */
#define OUT_ARRAY     /*!< @brief Out array parameter */
#define IN_OUT_ARRAY  /*!< @brief In/Out array parameter */
 /** @}
* End of VGC_PRM group belonging
*/
 /** @}
* End of VGC_COMMON group belonging
*/
#endif       /*VGC_IN_OUT_H_*/

