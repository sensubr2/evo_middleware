/*
 * Copyright (c) NDS Limited 2012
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
#ifndef BITOPS_H
#define BITOPS_H

#include <stdint.h>
#include "ums_test.h"

/** Do a binary search to locate the offset of the least significant
 * bit which is set.
 *
 * @param[in] v integer in which to locate bit.
 *
 * @return offset of least significant set bit.
 *
 * The offset is 0 indexed. i.e the least significant bit is at 0, and
 * the most significant bit is at offset 31.  If no bits are set we
 * return 32.
 */
int get_ls_set_bit_32(uint32_t v);

/** Do a binary search to locate the offset of the least significant
 * bit which is set.
 *
 * @param[in] v integer in which to locate bit.
 *
 * @return offset of least significant set bit.
 *
 * The offset is 0 indexed. i.e the least significant bit is at 0, and
 * the most significant bit is at offset 31.  If no bits are set we
 * return 16.
 */
int get_ls_set_bit_16(uint16_t v);

/** Do a binary search to locate the offset of the most significant
 * bit which is set.
 *
 * @param[in] v integer in which to locate the bit.
 *
 * @return offset of most significant set bit.
 *
 * The offset is 0 indexed. i.e the least significant bit is at 0, and
 * the most significant bit is at offset 31.  If no bits are set we
 * return 32.
 */
int get_ms_set_bit_32(uint32_t v);

/** Do a binary search to locate the offset of the most significant
 * bit which is set.
 *
 * @param[in] v integer in which to locate the bit.
 *
 * @return offset of most significant set bit.
 *
 * The offset is 0 indexed. i.e the least significant bit is at 0, and
 * the most significant bit is at offset 31.  If no bits are set we
 * return 16.
 */
int get_ms_set_bit_16(uint16_t v);

#endif /* BITOPS_H */
