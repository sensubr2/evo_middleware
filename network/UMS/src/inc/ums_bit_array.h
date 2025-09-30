/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_BIT_ARRAY_H_
#define UMS_BIT_ARRAY_H_

#include <stdint.h>
#include <stdbool.h>

/** @cond PRIVATE_API */

/* This file implements bit arrays in the UMS server memory pool. */

/** @defgroup UMS_CDS_BIT_ARRAY Bit array creation and manipulation.
 * @ingroup  UMS_COMMON
 *
 * This module provides the facility to have bit fields of arbitrary length,
 * to set and unset certain bits and to be able check for particular bits
 * being set.
 * Bits are named by their index in the array. The numbering is zero indexed.
 *
 * These functions are for bit manipulation across arrays such that the bitwise
 * operations are not limited by the processor architecture. The interface is
 * trusting, incoming pointers are not checked against NULL.
 *
 *  @{
 */

/** forward declaration */
struct bit_array;

/** Function for creating a bit array.
 *
 * @param[in] largest_value - largest value that will be set in this bit array.
 *
 * @retval NULL - no memory left.
 * @retval valid pointer otherwise.
 */
struct bit_array *UMS_BITARRAY_Alloc(uint32_t largest_value);

/** Function for freeing a bit array.
 *
 * @param[in] ba - bit_array to free.
 *
 */
void UMS_BITARRAY_Free(struct bit_array *ba);

/** Function for setting bits in a bit array.
 *  The bits to set are indicated by an array of the indexes of the bits.
 *
 * @param[in] ba - bit array.
 * @param[in] bit_indices - list of bits to set.
 * @param[in] n_bits - length of bit indices array
 *
 */
void UMS_BITARRAY_SetBits(struct bit_array *ba,
                          const uint32_t *bit_indices,
                          size_t n_bits);

/** Function for unsetting bits in a bit array.
 *  The bits to clear are indicated by an array of the indexes of the bits.
 *
 * @param[in] ba - bit array.
 * @param[in] bit_indices - list of bits to unset.
 * @param[in] n_bits - length of bit indices array
 *
 */
void UMS_BITARRAY_UnSetBits(struct bit_array *ba,
                            const uint32_t *bit_indices,
                            size_t n_bits);

/** Function for setting a single bit in a bit array.
 *
 * @param[in] ba - bit array.
 * @param[in] bit_value - bit to set.
 *
 */
void UMS_BITARRAY_SetBit(struct bit_array *ba, uint32_t bit_value);

/** Function for unsetting a single bit in a bit array.
 *
 * @param[in] ba - bit array.
 * @param[in] bit_value - bit to unset.
 *
 */
void UMS_BITARRAY_UnSetBit(struct bit_array *ba, uint32_t bit_value);

/** Function for checking a bit in a bit array.
 *
 * @param[in] ba - bit array.
 * @param[in] bit_value - bit to check.
 *
 * @return boolean
 */
bool UMS_BITARRAY_CheckBit(const struct bit_array *ba, uint32_t bit_value);

/** Function for performing a bitwise OR on two bit arrays into a third.
 *  The output array must have been created by a call to UMS_BITARRAY_Alloc,
 *  and all three arrays must be of the same size.
 *
 * @param[in] a - first bit array to OR.
 * @param[in] b - second bit array to OR.
 * @param[out] out - output bit array.
 *
 */
void UMS_BITARRAY_BitwiseOREquals(const struct bit_array *a,
                                  const struct bit_array *b,
                                  struct bit_array *out);

/** Function for performing a bitwise AND on two bit arrays into a third.
 *  The output array must have been created by a call to UMS_BITARRAY_Alloc,
 *  and all three arrays must be of the same size.
 *
 * @param[in] a - first bit array to AND.
 * @param[in] b - second bit array to AND.
 * @param[out] out - output bit array.
 *
 */
void UMS_BITARRAY_BitwiseANDEquals(const struct bit_array *a,
                                   const struct bit_array *b,
                                   struct bit_array *out);

/** Sets all bits in a bit array.
 *
 * @param[in] ba - bit array.
 *
 */
void UMS_BITARRAY_SetAllBits(struct bit_array *ba);

/** Unsets all bits in a bit array.
 *
 * @param[in] ba - bit array.
 *
 */
void UMS_BITARRAY_UnSetAllBits(struct bit_array *ba);

/** Gets the largest bit value of a bit array.
 *
 * @param[in] ba - bit array.
 *
 * @return largest_value.
 */
uint32_t UMS_BITARRAY_GetLargestValue(const struct bit_array *ba);

/** Counts number of set bits in a bit array.
 *
 * @param[in] ba - bit array to count number of set bits.
 *
 * @return number of set bits in bit array.
 */
uint32_t UMS_BITARRAY_CountBits(const struct bit_array *ba);

/** @} */

/** @endcond */

#endif /* UMS_BIT_ARRAY_H_ */

