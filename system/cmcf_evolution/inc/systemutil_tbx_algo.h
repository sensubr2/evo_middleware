/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2008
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
 *
 * @endverbatim
 *
 */

#ifndef _SYSTEMUTIL_TBX_ALGO_H_
#define _SYSTEMUTIL_TBX_ALGO_H_

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/

#include <stdint.h>

#include "system_common.h"

#include "systemutil_common.h"
#include "systemutil_ctx.h"

/**
 * @ingroup SYSTEMUTIL_TBX
 *
 * @{
 */
#ifdef __cplusplus
extern  "C"
{
#endif

/******************************************************************************/
/**************************** I N T E R F A C E S *****************************/
/******************************************************************************/

/**
  * @brief Input value to start a new CRC32 computation. See SYSTEMUTIL_TBX_ALGO_ComputeCRC32().
  */
#define SYSTEMUTIL_TBX_CRC32_SEED 0xFFFFFFFFU

/**
 * @enum SYSTEMUTIL_HASH_DIGEST_Algorithm
 * @brief The different algorithm currently supported by the library.
 */
 #if 0
typedef enum
{
  SYSTEMUTIL_TBX_CRC32_ALGO_UNDEF = 0U,
  SYSTEMUTIL_TBX_CRC32_ALGO_NORMAL,   /* Assumes the most significant bit within a byte is the first bit and hence uses the polynomial 0x04C11DB7  */
  SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED, /* Assumes the least significant bit within a byte is the first bit and hence uses the polynomial 0xEDB88320 */
  SYSTEMUTIL_TBX_CRC32_ALGO_LAST_VALUE

} SYSTEMUTIL_TBX_CRC32_Algo;
#endif

/**
 * @brief Initialize the SYSTEMUTIL_TBX_ALGO sub-library
 *
 * @pre The function SYSTEMUTIL_TBX_Init() must have been called beforehand.
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_Init() call.
 */
extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_Init(void);

/**
 * @brief Compute the Greatest Common Divisor
 *
 * @param[in] ctx pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in] u a unsigned integer.
 * @param[in] v a unsigned integer.
 * @param[out]  gcd pointer to a unsigned integer containing the result of gcd(u,v).
 *
 * @see http://mathworld.wolfram.com/GreatestCommonDivisor.html
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_ALGO_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER    'gcd' parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 */
extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_ComputeGCD(SYSTEMUTIL_CTX_Context ctx, uint32_t u, uint32_t v, uint32_t * gcd);

/**
 * @brief Compute the Least Common Multiple
 *
 * LCM(a,b) = (ab) / GCD(a,b)
 *
 * @param[in] ctx pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in] u a unsigned integer.
 * @param[in] v a unsigned integer.
 * @param[out]  lcm pointer to a unsigned integer containing the result of lcm(u,v).
 *
 * @see http://mathworld.wolfram.com/LeastCommonMultiple.html
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_ALGO_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER    'lcm' parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 */
extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_ComputeLCM(SYSTEMUTIL_CTX_Context ctx, uint32_t u, uint32_t v, uint32_t * lcm);

/**
 * @brief Standard computation method for 16-bit CRC checksums, using the coefficients from the CCITT standard.
 *
 * @param[in]   ctx   pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]   data    pointer to a data area for which the CRC checksum shall be computed.
 * @param[in]   data_len  size of the data area for which the CRC checksum shall be computed.
 * @param[in/out] crc16   pointer to a memory area which initializes the CRC computation algorithm in input and contains the computed CRC in output.
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_ALGO_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER    'crc16' parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER   the 'data_len' argument is equal to 0U.
 *
 */
extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_ComputeCRC16(SYSTEMUTIL_CTX_Context ctx, const uint8_t * data, uint32_t data_len, uint16_t * crc16);

/**
 * @brief Standard computation method for 32-bit CRC checksums
 *
 * @param[in]     ctx       pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]     type      the exact type of algorithm that should be used to compute the CRC checksum.
 * @param[in]     data      pointer to a data area for which the CRC checksum shall be computed.
 * @param[in]     data_len  size of the data area for which the CRC checksum shall be computed.
 * @param[in/out] crc32     pointer to a memory area which initializes the CRC computation algorithm (see SYSTEMUTIL_TBX_CRC32_SEED when
 *                          computing a new CRC32) in input and contains the computed CRC in output.
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_ALGO_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER    'crc32' parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER   the 'data_len' argument is equal to 0U.
 * @retval #SYSTEMUTIL_STATUS_FAILED    the 'type' parameter is unknown
 */
extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_ComputeCRC32(SYSTEMUTIL_CTX_Context ctx,
                                                      SYSTEMUTIL_TBX_CRC32_Algo type,
                                                      const uint8_t* data,
                                                      uint32_t data_len,
                                                      uint32_t* crc);

/**
 * @brief Compute the Luhn number of an array of digits.
 *
 * References:
 *  - http://www.hackfaq.org/smart-card.shtml
 *  - http://www.ee.unb.ca/tervo/ee4253/luhn.html
 *  - http://en.wikipedia.org/wiki/Luhn_algorithm
 *
 * @note a digit is a number in range [0-9]
 *
 * @param[in] ctx   pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in] digit_array pointer to a digit array for which the Luhn number shall be computed.
 * @param[in] digit_array_len size of the digit array for which the Luhn number shall be computed.
 * @param[out]  luhn    pointer to a memory area which contains the computed Luhn number.
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_ALGO_Init() call.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER    'luhn' parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the context 'ctx' is invalid (see SYSTEMUTIL_CTX_ContextCreate() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER   the 'digit_array_len' argument is equal to 0U or one of the digit is not in the range [0-9].
 *
 */
extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_ComputeLUHN(SYSTEMUTIL_CTX_Context ctx, const uint8_t * digit_array, uint32_t digit_array_len, uint8_t * luhn);

/**
 * @brief Release all ressources associated to SYSTEMUTIL_TBX_ALGO sub-library
 *
 * @retval #SYSTEMUTIL_STATUS_OK      action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NOT_INITIALISED   the sub-library has not been initialised via SYSTEMUTIL_TBX_ALGO_Init() call.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_Term(void);

#ifdef __cplusplus
};
#endif

/**
 * @}
 */

#endif         /* _SYSTEMUTIL_TBX_ALGO_H_ */
