/*
 * Copyright (c) NDS Limited 2010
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
 *
 * File :        dstring.h
 * Description :
 */

#ifndef DSTRING_H_
#define DSTRING_H_

#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include "systemutil_xml.h"

/** @cond PRIVATE_API */

/** @defgroup DSTRING DOMString helpers
 * @ingroup VWSS_COMMON
 *
 * This module provides functions to manipulate DOMStrings.
 */

/** @addtogroup DSTRING
 * @{
 */

/** Declares a DOMString literal.
 */
#define D(x)            ((const DOMString)(x ""))

/** Returns DOMString pointing to the first occurrence of character in str.
 *
 * @param[in] str DOMString.
 *
 * @param[in] character character to be searched in input DOMString.
 *
 * @return DOMString pointing to the first occurrence of character in str.
 */
#define dstrchr(str, character) \
                ((DOMString)strchr((const char *)(str), (character)))

/** Returns DOMString pointing to the first occurrence of pattern in str.
 *
 * @param[in] str DOMString.
 *
 * @param[in] pattern sub-string to be searched in input DOMString.
 *
 * @return DOMString pointing to the first occurrence of pattern in str or
 * NULL.
 */
#define dstrstr(str,pattern) \
            ((DOMString)(strstr((const char *)(str), (const char *)(pattern))))

/** Compares characters in two DOMStrings.
 *
 * @param[in] s1 first DOMString for comparison.
 *
 * @param[in] s2 second DOMString for comparison.
 *
 * @return #0 indicates both DOMStrings are equal.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define dstrcmp(s1,s2) \
               (strcmp((const char *)(s1), (const char *)(s2)))

/** Case insensitive DOMString comparison.
 *
 * @param[in] s1 first DOMString for comparison.
 *
 * @param[in] s2 second DOMString for comparison.
 *
 * @return #0 indicates both DOMStrings are equal.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define dstrcasecmp(s1,s2) \
               (strcasecmp((const char *)(s1), (const char *)(s2)))

/** Compares first 'n' characters in two DOMStrings.
 *
 * @param[in] s1 first DOMString for comparison.
 *
 * @param[in] s2 second DOMString for comparison.
 *
 * @param[in] n maximum number of characters to be compared.
 *
 * @return #0 indicates both DOMStrings are equal up to first n characters.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define dstrncmp(s1,s2,n) \
                (strncmp((const char *)(s1), (const char *)(s2), (n)))

/** Compares characters in a string literal with a DOMString, up to the number
 * of characters in the string literal.
 *
 * @param[in] s1 string literal for comparison.
 *
 * @param[in] s2 DOMString for comparison.
 *
 * @return #0 indicates both s1 and s2 are equal up to first n characters.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */

#define dcstrcmp(s1,s2) \
             (strncmp((s1 ""), (const char *)(s2), sizeof(s1)))

/** Copies first 'n' characters of one DOMString to another.
 *
 * @param[out] dst destination DOMString.
 *
 * @param[in] src source DOMString.
 *
 * @param[in] n the number of characters to be copied.
 *
 * @return pointer to the destination DOMString.
 */
#define dstrncpy(dst,src,n) \
                ((DOMString)(strncpy((char *)(dst), (const char *)(src), (n))))

/** Returns number of characters in a DOMString.
 *
 * @param[in] s DOMString whose length is to be calculated.
 *
 * @return number of characters in s, excluding null character.
 */
#define dstrlen(s)        (strlen((const char *)(s)))

/** Concatenates a string to an existing string, up to the number
 * of characters in the source string literal.
 *
 * @param[in] s1 existing string
 *
 * @param[in] s2 string to append to \p s1
 *
 * @return pointer to \p s1
 */
#define dcstrcat(s1,s2) \
                (DOMString)(strncat((char *)(s1), "" s2, sizeof(s2)))

/** Concatenates a string to an existing string.
 *
 * @param[in] s1 existing string
 *
 * @param[in] s2 string to append to \p s1
 *
 * @return pointer to \p s1
 */
#define dstrcat(s1,s2) (DOMString)(strcat((char *)(s1), (const char *)(s2)))

/** Concatenates 'n' characters of one DOMString to another.
 *
 * @param[in] s1 existing string.
 *
 * @param[in] s2 string to append to \p s1.
 *
 * @param[in] n the number of characters from \p s2 to be appended to \p s1.
 *
 * @return pointer to \p s1.
 */
#define dstrncat(s1,s2,n)                                       \
    (DOMString)(strncat((char *)(s1), (const char *)(s2), (n)))

/** Returns a long int value for a DOMString w.r.t the given base.
 *
 * @param[in] str source DOMString.
 *
 * @param[in] buf if not null, stores address of first invalid
 * character from str.
 *
 * @param[in] base base numbering system of str.
 *
 * @return numeric value of the input DOMString.
 */
#define dstrtol(str, buf, base) \
                (strtol((const char *)(str), (char **)(buf), (base)))

/** Returns an unsigned long int value for a DOMString w.r.t the given base.
 *
 * @param[in] str source DOMString.
 *
 * @param[in] buf if not null, stores address of first invalid
 * character from str.
 *
 * @param[in] base base numbering system of str.
 *
 * @return numeric value of the input DOMString.
 */
#define dstrtoul(str, buf, base) \
                (strtoul((const char *)(str), (char **)(buf), (base)))

/** @} */

/** @endcond */

#endif /* DSTRING_H_ */
