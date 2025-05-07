/*-
 * Copyright (c) 1990, 1993
 *      The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *      This product includes software developed by the University of
 *      California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */
/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Treck strtol and strtoul "C" library functions
 *
 * Filename: trstrtox.c
 * Author: Emmanuel
 * Date Created: 02/23/1999
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:28  $
 * Version:  $Revision:   1.3  $
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"

/* Define unreferenced macro for PC-LINT compile error suppression */
#ifdef TM_LINT
LINT_UNREF_MACRO(LONG_MIN)
#endif/* TM_LINT */

#define LONG_MAX    TM_L(2147483647)     /* maximum (signed) long value */
#define LONG_MIN    -TM_L(2147483648)    /* minimum (signed) long value */
#define M_LONG_MIN  TM_UL(2147483648)    /* - LONG_MIN */
#define ULONG_MAX   TM_UL(0xffffffff)    /* maximum unsigned long value */

static ttUser32Bit tfStrToXL( const char TM_FAR          * nptr,
                                    char TM_FAR * TM_FAR * endptr,
                                    int                    base,
                                    int                    isUnsigned);

/*
 * Convert a string to a long integer.
 *
 * Ignores `locale' stuff.  Assumes that the upper and lower case
 * alphabets and digits are each contiguous.
 */
ttUserS32Bit tfStrToL( const char TM_FAR          * nptr,
                             char TM_FAR * TM_FAR * endptr,
                             int                    base )
{
    return (ttUserS32Bit) tfStrToXL(nptr, endptr, base, 0);
}

ttUser32Bit tfStrToUl( const char TM_FAR          * nptr,
                             char TM_FAR * TM_FAR * endptr,
                             int                    base)
{
    return tfStrToXL(nptr, endptr, base, 1);
}

static ttUser32Bit tfStrToXL (  const char TM_FAR          * nptr,
                                      char TM_FAR * TM_FAR * endptr,
                                      int                    base,
                                      int                    isUnsigned )
{
    const    char TM_FAR *s;
    ttUser32Bit          acc;
    unsigned char        c;
    ttUser32Bit          cutoff;
    ttUser32Bit          cutlim;
             int         neg;
             int         any;

    /*
     * See strtol for comments as to the logic used.
     */
    s = nptr;
    neg = 0;
    acc = 0;
    if (nptr == (const char TM_FAR *)0)
    {
        goto strtoxExit;
    }
    /*
     * Skip white space and pick up leading +/- sign if any.
     * If base is 0, allow 0x for hex and 0 for octal, else
     * assume decimal; if base is already 16, allow 0x.
     */
    do
    {
        c = (unsigned char)*s++;
    } while (tm_isspace(c));

    if (c == '-')
    {
        neg = 1;
        c = (unsigned char)*s++;
    }
    else
    {
        if (c == '+')
        {
            c = (unsigned char)*s++;
        }
    }
    if ((base == 0 || base == 16) && c == '0' && (*s == 'x' || *s == 'X'))
    {
        c = (unsigned char)s[1];
        s += 2;
        base = 16;
    }
    if (base == 0)
    {
        base = c == '0' ? 8 : 10;
    }
    /*
     * Compute the cutoff value between legal numbers and illegal
     * numbers.  That is the largest legal value, divided by the
     * base.  An input number that is greater than this value, if
     * followed by a legal input character, is too big.  One that
     * is equal to this value may be valid or not; the limit
     * between valid and invalid numbers is then based on the last
     * digit.  For instance, if the range for longs is
     * [-2147483648..2147483647] and the input base is 10,
     * cutoff will be set to 214748364 and cutlim to either
     * 7 (neg==0) or 8 (neg==1), meaning that if we have accumulated
     * a value > 214748364, or equal but the next digit is > 7 (or 8),
     * the number is too big, and we will return a range error.
     *
     * Set any if any `digits' consumed; make it negative to indicate
     * overflow.
     */
    if (isUnsigned == 0)
    {
/* tfStrToL() */
        if (neg)
        {
            cutoff = M_LONG_MIN;
        }
        else
        {
            cutoff = LONG_MAX;
        }
        cutlim = cutoff % (ttUser32Bit)base;
        cutoff /= (ttUser32Bit)base;
    }
    else
    {
/* tfStrToUL() */
        cutoff = (ttUser32Bit)ULONG_MAX / (ttUser32Bit)base;
        cutlim = (ttUser32Bit)ULONG_MAX % (ttUser32Bit)base;
    }
    for (any = 0;; c = (unsigned char)*s++)
    {
        if (!tm_isascii(c))
        {
            break;
        }
        if (tm_isdigit(c))
        {
            c -= '0';
        }
        else
        {
            if (tm_isupper(c))
            {
                c -= 'A' - 10;
            }
            else
            {
                if (tm_islower(c))
                {
                    c -= 'a' - 10;
                }
                else
                {
                    break;
                }
            }
        }
        if (c >= ((unsigned char) base) )
        {
            break;
        }
        if (any < 0 || acc > cutoff || (acc == cutoff && 
                                                    c > (unsigned char) cutlim))
        {
            any = -1;
        }
        else
        {
            any = 1;
            acc *= (ttUser32Bit)base;
            acc += c;
        }
    }
    if (any < 0)
    {
        if (isUnsigned == 0)
        {
/* tfStrToL() */
            if (neg)
            {
                acc = M_LONG_MIN;
            }
            else
            {
                acc = LONG_MAX;
            }
        }
        else
        {
/* tfStrToUL() */
            acc = ULONG_MAX;
        }
    }
    else
    {
        if (neg)
        {
            acc = (ttUser32Bit) -(ttUserS32Bit)acc;
        }
    }
    if ( endptr != (char TM_FAR * TM_FAR *)0 )
    {
        *endptr = (char TM_FAR *)(any ? s - 1 : nptr);
    }
strtoxExit:
    return (acc);
}
