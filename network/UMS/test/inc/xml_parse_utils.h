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

#ifndef XML_PARSE_UTILS_H
#define XML_PARSE_UTILS_H

#include <stdint.h>
#include <stdbool.h>

#include "ixml.h"
#include "nds/xstd.h"

/** Convert a Boolean style text string to a simple Boolean.
 *
 * The following strings convert to false:
 *
 *  "0", "off", "false"
 *
 * The following strings convert to true:
 *
 * "on", "true"
 *
 * In addition, any non-0 decimal integer representation shall return
 * true.
 *
 * The comparison will ignore case.
 *
 * @param value - NULL terminated string
 *
 * @return \p true or \p false
 */
bool XML_parseBool(const DOMString value);

/** Convert a text string to an integer.
 *
 * The function will recognize standard decimal, octal and hexadecimal
 * representations of numbers.
 *
 * If the string represents an integer that cannot be represented in a
 * uint32_t, then the closest value shall be returned.
 *
 * If the string does not represent a number, then 0 (zero) shall be
 * returned.
 *
 * @param[in] value - NULL terminated string
 *
 * @return integer value
 */
uint32_t XML_parseUint32(const DOMString value);

/** Converts a DOMString to an unsigned 64-bit integer.
*
* The function will recognize standard decimal, octal and hexadecimal
* representations of numbers. It just operates on the value and does not take
* care of any prefixes with the value, like 0x,0, +,- etc.
*
* If the string represents an integer that cannot be represented in a
* xuint64_t, then the closest value shall be returned.
*
* If the string does not represent a number, then 0 (zero) shall be
* returned.
*
* @param[in] value - NULL terminated string
*
* @param[out] out - Pointer to 64-bit variable to hold the result
*
* @return None
*/
void XML_parseXuint64(const DOMString value, xuint64_t *out);

#endif /* XML_PARSE_UTILS_H */
