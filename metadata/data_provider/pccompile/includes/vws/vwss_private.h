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
 *
 * File :        vwss_private.h
 * Description : VWSS definitions shared between client and server
 */

#ifndef VWSS_PRIVATE_H_INCLUDED
#define VWSS_PRIVATE_H_INCLUDED

/** @cond PRIVATE_API */

/** @defgroup VWSS_INTERNAL VWSS internals
 *
 */

/** @defgroup VWSS_COMMON Common modules
 * @ingroup VWSS_INTERNAL
 *
 * Functionality available to VWSS server and client
 */

/** @defgroup VWSS_TYPES VWSS types
 * @ingroup VWSS_INTERNAL
 *
 * Generic types.
 */

/** @addtogroup VWSS_TYPES
 *
 * @{
 */

#ifdef VWSS_TEST
#define VWSS_STATIC
#else
#define VWSS_STATIC static
#endif

/** Offset for custom error types from internal cfg interface */
#define VWSS_STATUS_CFG 0x40u

/** Offset for custom error types from internal diag interface */
#define VWSS_STATUS_DIAG 0x50u

/** Offset for custom error types from internal mem interface */
#define VWSS_STATUS_MEM 0x60u

/** Offset for custom error types from internal xml to list interface */
#define VWSS_STATUS_XML 0x70u

/** Offset for custom error types from internal cds interface */
#define VWSS_STATUS_CDS 0x80u

/** Offset for custom error types from internal PCAT interface */
#define VWSS_STATUS_PCAT 0x90u

/** Offset for custom error types from internal SBM interface */
#define VWSS_STATUS_SBM 0xA0u

/** Offset for custom error types from internal DXML formatter */
#define VWSS_STATUS_DXML 0xB0u

/** Offset for custom error types from internal SBM CONFLICT(CNFR) formatter */
#define VWSS_STATUS_CNFR 0xC0u

/** Offset for custom error types from internal SP SBM interface */
#define VWSS_STATUS_SP_SBM 0xD0u

/** Offset for custom error types from internal HN SIM interface */
#define VWSS_STATUS_SIM 0xF0u

/*** Section to appease PC-LINT **/
#if defined(_lint) || defined (__KLOCWORK__)

/** Used to mark function unused parameters.
 *
 * This should only be necessary in functions that get assigned to a
 * callback. Its purpose is to silence static analysis tools.
 */
#define UNUSED(x) ((x) = (x))

/** Used to mark function non const parameters.
 *
 * This should only be necessary in functions that get assigned to a
 * callback, one of whose parameters is a non-const pointer (ie. you
 * are allowed to modify the data). Its purpose is to silence static
 * analysis tools.
 *
 * 818: "Pointer parameter 'Symbol' (Location) could be declared as
 * pointing to const [MISRA 2004 Rule 16.7]"
 */
#define NOT_MODIFIED(x) (*(x) = *(x))

/** Used to mark a variable as only being used when diag messages are compiled
 * in.
 */
#define USED_DBG_ONLY(x) ((x) = (x))

/** Place within a function to allow pointer arithmetic.
 * 946: "Relational or subtract operator applied to pointers"
 */
#define ALLOW_POINTER_ARITHMETIC() /*lint --e{946} */ do { } while (0)

/** Place just above the line at which you want to allow casting between int and
  * pointer and vice versa. It's scope is only the line following it, and not
  * the whole function. Should only be used where e.g. a uint32_t user tag is
  * passed to another component and we want to pass a pointer to an internal
  * structure, for example the SSM UPNP interface.
  * 923: "Cast from Type to Type"
  */
#define ALLOW_CAST_BETWEEN_PTR_AND_UINT32() /*lint -e{923)} */

/** Used to mark function non const parameters.
 *
 * This is used in functions where although the contents of the
 * parameter are not modified, the contents pointed to by the
 * parameter may be. Its purpose is to silence static analysis tools.
 *
 * 818: "Pointer parameter 'Symbol' (Location) could be declared as
 * pointing to const [MISRA 2004 Rule 16.7]"
 */
#define NON_CONST(x) (*(x) = *(x))

#else

#define UNUSED(x) do { } while(0)
#define NOT_MODIFIED(x) do { } while(0)
#define USED_DBG_ONLY(x) do { } while(0)
#define ALLOW_POINTER_ARITHMETIC() do { } while(0)
#define ALLOW_CAST_BETWEEN_PTR_AND_UINT32() /* No do..while, as ; not wanted */
#define NON_CONST(x) do { } while(0)

#endif

/*******************/
/* Missing defines */

/* This should be defined in <stdint.h> */
#ifndef UINT8_MAX
#define UINT8_MAX 255
#endif

/* This should be defined in <stdint.h> */
#ifndef UINT16_MAX
#define UINT16_MAX 65535
#endif

/* This should be defined in <stdint.h> */
#ifndef UINT32_MAX
#define UINT32_MAX 4294967295u
#endif


/*****************/
/* Handy defines */

/** Maximum length of a printf string formatted with %u */
#define STR_FORMATTED_UINT_STORAGE      (11) /* 10 + 1 */

/** Maximum length of a printf string formatted with %d */
#define STR_FORMATTED_INT_STORAGE       (12) /* 11 + 1 */

/** Length of a printf string formatted with %08x */
#define STR_FORMATTED_HEXUINT_STORAGE   (9) /* 8 + 1 */

/** Length of a printf string formatted with %016x */
#define STR_FORMATTED_HEXUINT64_STORAGE (17) /* 16 + 1 */

/** Maximum length of a printf string formatted from a 64 bit number with %lu */
#define STR_FORMATTED_UINT64_STORAGE    (21) /* 20 + 1 */


/****************/
/* Handy Macros */

/** Calculate the number of elements of an array (NOT the number of bytes). */
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/** Local implementation of strcmp for comparison with string literals.
 *
 * Use of strcmp is forbidden, this macro is for use with string literals.
 * The first parameter, "x" MUST be a string literal. Attempts to use a non
 * literal string for parameter x will cause a compile error.
 */
#define STRCMP(x,y) strncmp(x "", (y), sizeof(x))

/** Local implementation of strcat for concatenating string literals.
 *
 * Use of strcat is forbidden, this macro is for use with string literals.
 * The second parameter, "y" MUST be a string literal. Attempts to use a non
 * literal string for parameter y will cause a compile error.
 */
#define STRCAT(x,y) strncat((x), "" y, sizeof(y))

/** @} */

/** @endcond */

#endif /* VWSS_PRIVATE_H_INCLUDED */
