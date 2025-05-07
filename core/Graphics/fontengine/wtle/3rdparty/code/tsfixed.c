/*****************************************************************************
 *
 *  tsfixed.c  - The implementation of some fixed point utilities.
 *
 *  Copyright (C) 2002, 2012, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfixed.h"
#include "tsproj.h"
#define ITYPE_MATH
/* Get external fixed-point math library */
#ifdef ITYPE_MATH

/*lint save */ /* save our normal lint settings before temporarily disabling some messages for iType */
/*lint -e704 */ /* Shift right of signed quantity (long) [iType allows this in their lint configuration] */
#ifdef TS_INCLUDE_FS_ITYPE
#include "fs_itype.h"           /* this file was introduced in iType 4.0 */
#else
#include "fs_api.h"             /* this file is present in iType 2.3 and later */
#endif
/*lint restore */ /* restore our normal lint settings */

#elif UFST_MATH
#include "cgconfig.h"
#include "ufstport.h"
#include "ifmem.h"
#include "fscdefs.h"
#include "fontmath.h"
#include "shareinc.h"

#elif FF_MATH
#include "ffinclude.h"
#include FF_DTYPES_HEADER
#include FF_T2K_HEADER
#include FF_UTIL_HEADER

#elif NO_MATH

/* NOTE: These stub functions are enabled when building the WorldType Shaper
 *       product, which on its own does not need fixed point math functions.
 *       When building the WTLE product, the implementation of these functions
 *       is provided by the underlying font engine. If you hit one of the
 *       assertions below: If you are trying to build WTLE (with either iType
 *       or UFST), if using Visual Studio, make sure you dependencies are set
 *       so that the configuration of the base library is either Debug(Release)
 *       -iTypeMath or Debug(Release)-UFSTMath). If using makefiles, make
 *       sure that ITYPE_MATH or UFST_MATH is defined when building the base
 *       library.  If you are building WTShaper, you have put a call to
 *       one of the TsFixed_mul, TsFixed_div, or TsFixed_mulDiv in your code.
 *       Options include directly calling your own fixed math routines, or
 *       redirecting the below functions to call them. Note that some
 *       functions in the wtleutil library which use fixed point functions
 *       will not operate correctly unless these stubs are implemented. */

static TsFixed FixMul(TsFixed a, TsFixed b)
{
    TS_ASSERT(0); /* see note above */
    TS_UNUSED_PARAMETER(a);
    TS_UNUSED_PARAMETER(b);
    return 0;
}

static TsFixed FixDiv(TsFixed a, TsFixed b)
{
    TS_ASSERT(0); /* see note above */
    TS_UNUSED_PARAMETER(a);
    TS_UNUSED_PARAMETER(b);
    return 0;
}

static TsFixed ShortMulDiv(TsFixed a, TsFixed b, TsFixed c)
{
    TS_ASSERT(0); /* see note above */
    TS_UNUSED_PARAMETER(a);
    TS_UNUSED_PARAMETER(b);
    TS_UNUSED_PARAMETER(c);
    return 0;
}

#else

#pragma message("\n****************************************************")
#pragma message("\n Configuration error in tsfixed.c")
#pragma message("\n Need iType or UFST fixed-point math library")
#pragma message("\n Make sure ITYPE_MATH or UFST_MATH is defined")
#pragma message("\n****************************************************")

#endif


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsFixed
TsFixed_mul(TsFixed a, TsFixed b)
{
    return (FixMul(a, b));
}

TsFixed
TsFixed_div(TsFixed a, TsFixed b)
{
    return (FixDiv(a, b));
}

TsFixed
TsFixed_mulDiv(TsFixed a, TsFixed b, TsFixed c)
{
    return (ShortMulDiv(a, b, c));
}

/*
   Making exported functions dependent on TS_NDEBUG will cause trouble with
   Symbian builds because the ".def" file is shared between release and
   debug builds, and the mapping to exported functions gets confused.

   To use TsFixed_toString define NEED_TSFIXED_TO_STRING and uncomment
   the line that calls sprintf(). This line doesn't conform to portability
   rules because sprintf is directly called.
*/
#ifdef NEED_TSFIXED_TOSTRING
TsChar *
TsFixed_toString(TsFixed fix, TsChar *str)
{
    TsBool neg;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(str);

    if (fix < 0)
    {
        neg = TRUE;
        fix = -fix;
    }
    else neg = FALSE;

    /*
       This is a less accurate, but more portable solution, and is
       probably good enough.
    */

    /*
    sprintf(str, "%c%d.%09u", neg ? '-' : ' ', (fix >> 16),
            (((TsUInt32)(fix & 0xFFFF) * 61035) + 2) >> 2);
    */

    /*
       For more accurate solution on MS Windows, use this:
       sprintf(str, "%c%d.%09u", neg ? '-' : ' ', (fix >> 16),
           (TsUInt32)(((__int64)(fix & 0xFFFF) * 1000000000) + 32768) / 65536);
    */

    return(str);
}
#endif

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
