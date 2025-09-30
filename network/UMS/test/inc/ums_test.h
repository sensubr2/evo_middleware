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
#ifndef UMS_TEST_H
#define UMS_TEST_H

#include <stdio.h>
#include <CUnit.h>


/** Place within a function to allow pointer arithmetic.
 * MISRA rule 946 : "Relational or subtract operator applied to pointers"
 */
#ifndef  ALLOW_POINTER_ARITHMETIC
#define ALLOW_POINTER_ARITHMETIC() /*lint --e{946} */ do { } while (0)
#endif

/** Place just above the line at which you want to allow casting between int and
  * pointer and vice versa. It's scope is only the line following it, and not
  * the whole function.
  */
#ifndef ALLOW_CAST_BETWEEN_PTR_AND_UINT32
#define ALLOW_CAST_BETWEEN_PTR_AND_UINT32() /*lint -e{923)} */
#endif

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

#ifndef UNUSED
#define UNUSED(x) (x = x)
#endif

#ifndef USED_DBG_ONLY
#define USED_DBG_ONLY(x) (x = x)
#endif

#ifndef NON_CONST
#define NON_CONST(x) (x = x)
#endif

#ifndef U
#define U(x) ((const UMS_String)(x ""))
#endif

#define RESOURCE_ROOT "/NDS/res/"

/** Maximum length of a printf string formatted with %u */
#define STR_FORMATTED_UINT_STORAGE      (10 + 1)

/** Maximum length of a printf string formatted from a 64 bit number with %lu */
#define STR_FORMATTED_UINT64_STORAGE    (20 + 1)

/** Length of a string for a time formatted as %04u-%02u-%02uT%02u:%02u:%02uZ */
#define STR_FORMATTED_DATE_TIME_STORAGE (20 + 1)

#define MDBG(x) printf x

#ifdef RELEASE /* defined by the build system when NDS_BUILD_TYPE=release */
#define DBG(x)
#else
#define DBG(x) do { printf("F:%s L:%u ", __FILE__, __LINE__); printf x; } while (0)
#endif

/** Mark the start of a test suite run. */
#define DBG_START_SUITE()                                       \
    do {                                                        \
        CU_pSuite dbg__suite = CU_get_current_suite();          \
        MDBG(("Starting test suite: %s\n", dbg__suite->pName)); \
    } while (0)

/** Mark the start of a particular test. */
#define DBG_START_TEST()                                        \
    do {                                                        \
        CU_pTest dbg__test = CU_get_current_test();             \
        MDBG(("Starting test:       %s\n", dbg__test->pName));  \
    } while (0)

/* Pre-C99 compilers support inlining via:
 * MS: __inline
 * GCC: __inline __inline__
 */
#if (!defined(__STDC_VERSION__)) || (__STDC_VERSION__ < 199901L)
#define inline __inline
#endif

#if (defined(PLATFORM_NDS_INTEL_X86_WIN_STBS_01) || \
     defined(PLATFORM_NDS_INTEL_X86_WIN_STBS_02))

#ifdef _MSC_VER
/* This is the Microsoft compiler */
#define SW_BREAKPOINT() __asm int 3
#else
/* Assume GCC syntax */
#define SW_BREAKPOINT() asm("int $3")
#endif

#else /* !STBS */
#define SW_BREAKPOINT()
#endif /* STBS */

/* Redefine CU_ASSERT to remove multiple MISRA warnings */
#ifdef CU_ASSERT
#undef CU_ASSERT
#endif
#define CU_ASSERT(value)                                                \
    do { bool CU_temp = (value);                                        \
        (void) CU_assertImplementation((CU_temp), __LINE__,             \
                                       ("CU_ASSERT(" #value ")"),       \
                                       __FILE__, "", false);            \
    } while (0)

/* Redefine CU_ASSERT_FATAL to remove multiple MISRA warnings */
#ifdef CU_ASSERT_FATAL
#undef CU_ASSERT_FATAL
#endif
#define CU_ASSERT_FATAL(value)                                          \
    do { bool CU_temp = (value);                                        \
        (void) CU_assertImplementation((CU_temp), __LINE__,             \
                                       ("CU_ASSERT_FATAL(" #value ")"), \
                                       __FILE__, "", true);             \
    } while (0)

#endif /* UMS_TEST_H */
