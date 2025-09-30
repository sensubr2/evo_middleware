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
 *
 * File :        ustring.h
 * Description :
 */

#ifndef USTRING_H_
#define USTRING_H_

#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "ums_common.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_STRING UMS String helpers
 * @ingroup UMS_COMMON
 *
 * This module provides functions to manipulate UMS_Strings.
 */

/** @addtogroup UMS_STRING
 * @{
 */

/** Declares a UMS_String literal.
 */
#define U(x)            ((const UMS_String)(x ""))

/** Declares a UMS char literal.
 */
#define UC(x)           ((uint8_t)(x))

/** Returns UMS_String pointing to the first occurrence of character in str.
 *
 * @param[in] str UMS_String.
 *
 * @param[in] character character to be searched in input UMS_String.
 *
 * @return UMS_String pointing to the first occurrence of character in str.
 */
#define ustrchr(str, character) \
                ((UMS_String)strchr((const char *)(str), (character)))

/** Returns UMS_String pointing to the last occurrence of character in str.
 *
 * @param[in] str UMS_String.
 *
 * @param[in] character character to be searched in input UMS_String.
 *
 * @return UMS_String pointing to the last occurrence of character in str.
 */
#define ustrrchr(str, character) \
                ((UMS_String)strrchr((const char *)(str), (character)))

/** Returns UMS_String pointing to the first occurrence of pattern in str.
 *
 * @param[in] str UMS_String.
 *
 * @param[in] pattern sub-string to be searched in input UMS_String.
 *
 * @return UMS_String pointing to the first occurrence of pattern in str or
 * NULL.
 */
#define ustrstr(str,pattern) \
            ((UMS_String)(strstr((const char *)(str), (const char *)(pattern))))

/** Compares characters in two UMS_Strings.
 *
 * @param[in] s1 first UMS_String for comparison.
 *
 * @param[in] s2 second UMS_String for comparison.
 *
 * @return #0 indicates both UMS_Strings are equal.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define ustrcmp(s1,s2) \
               (strcmp((const char *)(s1), (const char *)(s2)))

/** Case insensitive UMS_String comparison.
 *
 * @param[in] s1 first UMS_String for comparison.
 *
 * @param[in] s2 second UMS_String for comparison.
 *
 * @return #0 indicates both UMS_Strings are equal.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define ustrcasecmp(s1,s2) \
               (strcasecmp((const char *)(s1), (const char *)(s2)))

/** Compares first 'n' characters in two UMS_Strings.
 *
 * @param[in] s1 first UMS_String for comparison.
 *
 * @param[in] s2 second UMS_String for comparison.
 *
 * @param[in] n maximum number of characters to be compared.
 *
 * @return #0 indicates both UMS_Strings are equal up to first n characters.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */
#define ustrncmp(s1,s2,n) \
                (strncmp((const char *)(s1), (const char *)(s2), (n)))

/** Compares characters in a string literal with a UMS_String, up to the number
 * of characters in the string literal.
 *
 * @param[in] s1 string literal for comparison.
 *
 * @param[in] s2 UMS_String for comparison.
 *
 * @return #0 indicates both s1 and s2 are equal up to first n characters.
 *
 * @return #>1 indicates s1 is greater than s2.
 *
 * @return #<1 indicates s2 is greater than s1.
 */

#define ucstrcmp(s1,s2) \
             (strncmp((s1 ""), (const char *)(s2), sizeof(s1)))

/** Copies first 'n' characters of one UMS_String to another.
 *
 * @param[out] dst destination UMS_String.
 *
 * @param[in] src source UMS_String.
 *
 * @param[in] n the number of characters to be copied.
 *
 * @return pointer to the destination UMS_String.
 */
#define ustrncpy(dst,src,n) \
                ((UMS_String)(strncpy((char *)(dst), (const char *)(src), (n))))

/** Returns number of characters in a UMS_String.
 *
 * @param[in] s UMS_String whose length is to be calculated.
 *
 * @return number of characters in s, excluding null character.
 */
#define ustrlen(s)        (strlen((const char *)(s)))

/** Concatenates a string to an existing string, up to the number
 * of characters in the source string literal.
 *
 * @param[in] s1 existing string
 *
 * @param[in] s2 string to append to \p s1
 *
 * @return pointer to \p s1
 */
#define ucstrcat(s1,s2) \
                (UMS_String)(strncat((char *)(s1), "" s2, sizeof(s2)))

/** Concatenates a string to an existing string.
 *
 * @param[in] s1 existing string
 *
 * @param[in] s2 string to append to \p s1
 *
 * @return pointer to \p s1
 */
#define ustrcat(s1,s2) (UMS_String)(strcat((char *)(s1), (const char *)(s2)))

/** Concatenates 'n' characters of one UMS_String to another.
 *
 * @param[in] s1 existing string.
 *
 * @param[in] s2 string to append to \p s1.
 *
 * @param[in] n the number of characters from \p s2 to be appended to \p s1.
 *
 * @return pointer to \p s1.
 */
#define ustrncat(s1,s2,n) \
                (UMS_String)(strncat((char *)(s1), (const char *)(s2), n))

/** Returns a long int value for a UMS_String w.r.t the given base.
 *
 * @param[in] str source UMS_String.
 *
 * @param[in] buf if not null, stores address of first invalid
 * character from str.
 *
 * @param[in] base base numbering system of str.
 *
 * @return numeric value of the input UMS_String.
 */
#define ustrtol(str, buf, base) \
                (strtol((const char *)(str), (char **)(buf), (base)))

/** Returns an unsigned long int value for a UMS_String w.r.t the given base.
 *
 * @param[in] str source UMS_String.
 *
 * @param[in] buf if not null, stores address of first invalid
 * character from str.
 *
 * @param[in] base base numbering system of str.
 *
 * @return numeric value of the input UMS_String.
 */
#define ustrtoul(str, buf, base) \
                (strtoul((const char *)(str), (char **)(buf), (base)))

/** @} */

/** @endcond */

#endif /* USTRING_H_ */

