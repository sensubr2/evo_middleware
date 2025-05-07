/**
 * @file       str_limits.h
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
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
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       UTILITIES HELPER LIB internal interface
 */

#ifndef _STR_LIMITS_H_
#define	_STR_LIMITS_H_


#define	STORAGE_CHAR_BIT	8		/* number of bits in a char */
#define	STORAGE_MB_LEN_MAX	6		/* Allow 31 bit UTF2 */

/*
 * According to ANSI (section 2.2.4.2), the values below must be usable by
 * #if preprocessing directives.  Additionally, the expression must have the
 * same type as would an expression that is an object of the corresponding
 * type converted according to the integral promotions.  The subtraction for
 * INT_MIN, etc., is so the value is not unsigned; e.g., 0x80000000 is an
 * unsigned int for 32-bit two's complement ANSI compilers (section 3.1.3.2).
 * These numbers are for the default configuration of gcc.  They work for
 * some other compilers as well, but this should not be depended on.
 */
#define	STORAGE_SCHAR_MAX	0x7f		/* max value for a signed char */
#define	STORAGE_SCHAR_MIN	(-0x7f - 1)	/* min value for a signed char */

#define	STORAGE_UCHAR_MAX	0xff		/* max value for an unsigned char */

#ifdef __CHAR_UNSIGNED__
#define	STORAGE_CHAR_MAX	STORAGE_UCHAR_MAX	/* max value for a char */
#define	STORAGE_CHAR_MIN	0		/* min value for a char */
#else
#define	STORAGE_CHAR_MAX	STORAGE_SCHAR_MAX	/* max value for a char */
#define	STORAGE_CHAR_MIN	STORAGE_SCHAR_MIN	/* min value for a char */
#endif

#define	STORAGE_USHRT_MAX	0xffff		/* max value for an unsigned short */
#define	STORAGE_SHRT_MAX	0x7fff		/* max value for a short */
#define	STORAGE_SHRT_MIN	(-0x7fff - 1)	/* min value for a short */

#define	STORAGE_UINT_MAX	0xffffffffU	/* max value for an unsigned int */
#define	STORAGE_INT_MAX		0x7fffffff	/* max value for an int */
#define	STORAGE_INT_MIN		(-0x7fffffff - 1)	/* min value for an int */

/* Bad hack for gcc configured to give 64-bit longs. */

#if defined(__linux__) || defined(STBS)
#define	STORAGE_ULONG_MAX	0xffffffffffffffffUL
#define	STORAGE_LONG_MAX	0x7fffffffffffffffL
#define	STORAGE_LONG_MIN	(-0x7fffffffffffffffL - 1)
#else /*OS20 and other platforms which doesnt support native 64 bit integer support.*/
#define	STORAGE_ULONG_MAX	0xffffffffUL	/* max value for an unsigned long */
#define	STORAGE_LONG_MAX	0x7fffffffL	/* max value for a long */
#define	STORAGE_LONG_MIN	(-0x7fffffffL - 1)	/* min value for a long */
#endif

			/* max value for an unsigned long long */
#define	STORAGE_ULLONG_MAX	0xffffffffffffffffULL
#define	STORAGE_LLONG_MAX	0x7fffffffffffffffLL	/* max value for a long long */
#define	STORAGE_LLONG_MIN	(-0x7fffffffffffffffLL - 1)  /* min for a long long */

#if 0
#if !defined(_ANSI_SOURCE)
#define	SSIZE_MAX	INT_MAX		/* max value for a MHxFS_ssize_t */

#if !defined(_POSIX_SOURCE)
#define	SIZE_T_MAX	UINT_MAX	/* max value for a MHxFS_size_t */

/* Quads and long longs are the same size.  Ensure they stay in sync. */
#define	UQUAD_MAX	STORAGE_ULLONG_MAX	/* max value for a uquad_t */
#define	QUAD_MAX	STORAGE_LLONG_MAX	/* max value for a MHxFS_quad_t */
#define	QUAD_MIN	STORAGE_LLONG_MIN	/* min value for a MHxFS_quad_t */

#endif /* !_POSIX_SOURCE */
#endif /* !_ANSI_SOURCE */
#endif

#endif /* !_MACHINE_LIMITS_H_ */

