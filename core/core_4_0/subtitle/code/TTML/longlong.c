/* Copyright � 2004 - 2005 : NDS Ltd
 *
 *   PROPRIETARY & CONFIDENTIAL 
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
** PROJECT      : CMA-S
** PACKAGE      : Basic/Generic
**
** COMPONENT    : LongLong.c
** IDENTIFIER   : $Id: LongLong.c,v 1.1 2004/12/14 13:32:19 jfbertra Exp $
**
** CREATION     : 
** AUTHOR       : 
**
** DESCRIPTION  : 
*/
//#ifdef MH_CORE_4_0_TTXT
#if defined (MH_CORE_4_0_TTXT) || defined (ENABLE_TTML_SUBTITLES)
#include "fusion2core.h"
#endif


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#include "cwb_friend.h"
#include "longlong.h"
#if 0
#include <MhwTypes.h>
#include <MhwLongLong.h>
#include <MhwFloatingPoint.h>
#include <MhwDebug.h>


DEFINE_LONG_LONG_TMP_VARIABLE
DEFINE_LONG_LONG_CHECK_VARIABLE
#endif

#if 1
Int64 g_ll_for_macros;
/* 1 milliard */
static Int64 l1M = initint2ll(1000000000);
/* 10 milliards */
static Int64 l10M = initintint2ll(2, 0x540BE400);


/* For compatibility : should be removed */
char *ll_string(Int64 aLong, char *resultString);
char *ll_string(Int64 aLong, char *resultString)
{
    return ll2str(aLong, resultString);
}

/* This function converts an Int64 in c string
 * The resulting buffer must be larger than MAX_LENGTH_LONG
 * The resulting string is generated in decimal form
 */
char *
ll2str(Int64 aLong, char *resultString)
{
  /* optimization for small value */
  if (ll_high(aLong) == 0)
    {
      sprintf(resultString, "%d", ll_low(aLong));
    }
  else if ((ll_high(aLong) == (Int32)0xFFFFFFFF) &&
           ((Int32)ll_low(aLong) < 0) &&
            /* to avoid 0xFFFFFFFF80000000 */
           ((Int32)ll_low(aLong) > INT_MIN))
  {
      aLong = ll_neg(aLong);
      sprintf(resultString, "-%d", ll_low(aLong));
  }
  /* long min can't be negate */
  else if (ll_eq(aLong, ll_min_const))
  {
      strcpy(resultString, "-9223372036854775808");
  }
  else
  {
      Int64 quotient;
      Card32 value10M;
      Card32 value1M;

      if (ll_ltz(aLong))
        {
          *(resultString++) = '-';
          aLong = ll_neg(aLong);
        }
      
      /* > 10 milliards */
      quotient = ll_div(aLong, l10M);
      value10M = (Card32)ll2int(quotient);
      if (value10M > (Card32)0)
      {
        resultString += sprintf(resultString, "%d", value10M);
        aLong = ll_rem(aLong, l10M);
      }
      
      /* > 1 milliard */
      quotient = ll_div(aLong, l1M);
      value1M = (Card32)ll2int(quotient);
      if ((value10M > (Card32)0) || (value1M > (Card32)0))
      {
        resultString += sprintf(resultString, "%d", value1M);
        aLong = ll_rem(aLong, l1M);
        sprintf(resultString, "%09d", ll_low(aLong));
      } else {
        /* here value is obligatory in 32 bit */
        sprintf(resultString, "%d", ll_low(aLong));
      }
    }
  
  return resultString;
}

Int64
str2ll(const char *str, char **endptr, int base)
{
    Int64   ll_value = ll_zero_const;
    Int32   sign = 0; /* no sign defined by default */
    Int32   error = 0;
    
    /*MhwDbgSetError(ERR_NONE); */
    
    /* skip white spaces */
    while (isspace((int)*str))
        {str++;}
    
    /* skip otpional sign */
    switch (*str)
    {
    case '+': sign =  1; str++; break;
    case '-': sign = -1; str++; break;
    }
    
    /* Find base if none specified */
    if (base == 0)
    {
        if (*str == '0')
        {
            str++;
            if ((*str == 'x') || (*str == 'X'))
                {str++; base = 16;}
            else
                {base = 8;}
        }
        else
            {base = 10;}
    }
    
    /* base 10 numbers aremust be signed */
    if ((base == 10) && (sign == 0))
        {sign = 1;}
    
    if ((base >= 2) || (base <= 36))
    {
        Int64 ll_base;
        
        ll_base = int2ll(base);
        while (1)
        {
            char    digit = *str;
            Int64   ll_digit;
            Int64   ll_limit;
        
            if (isdigit((int)digit))
                {digit =(char)digit - (char)'0';}
            else if ((digit>= 'a') && (digit < 'z'))
                {digit = ((char)digit - (char)'a') + (char)10;}
            else if ((digit>= 'A') && (digit < 'Z'))
                {digit = ((char)digit - (char)'A') + (char)10;}
            else
                {break;}
            
            if ((digit < 0) || (digit >= base))
                {break;}
            
            str++;
            
            switch (sign)
            {
            case -1:
                ll_limit = ll_div(ll_min_const, ll_base);
                if (ll_lt(ll_value, ll_limit))
                {
                    /* overflow */
                    ll_value = ll_min_const;
                    error = 1;
                    continue;
                }
                break;
            case 0:
                /* for now do as for the positive numbers */
                ll_limit = ll_div(ll_max_const, ll_base);
                if (ll_gt(ll_value, ll_limit))
                {
                    /* overflow */
                    ll_value = ll_max_const;
                    sign = 1;
                    error = 1;
                    continue;
                }
                break;
            case 1:
                ll_limit = ll_div(ll_max_const, ll_base);
                if (ll_gt(ll_value, ll_limit))
                {
                    /* overflow */
                    ll_value = ll_max_const;
                    error = 1;
                    continue;
                }
                break;
            }
            
            ll_value = ll_mul(ll_value, ll_base);
            
            ll_digit = int2ll(digit);
            if (sign < 0)
                {ll_value = ll_sub(ll_value, ll_digit);}
            else
                {ll_value = ll_add(ll_value, ll_digit);}
            
            if ((sign == 0) && (ll_ltz(ll_value)))
                {sign = -1;}
            
            switch (sign)
            {
            case -1:
                if (ll_gtz(ll_value))
                {
                    /* overflow */
                    ll_value = ll_min_const;
                    error = 1;
                    continue;
                }
                break;
            case 0:
                if (ll_ltz(ll_value))
                    {sign = -1;}
                break;
            case 1:
                if (ll_ltz(ll_value))
                {
                    /* overflow */
                    ll_value = ll_max_const;
                    error = 1;
                    continue;
                }
                break;
            }
        }
    }
    else
        {error = 1;}
    
    if (endptr != (char **)NULL)
        {*endptr = (char *)str;}

#if 0
    if (MHW_DBG_IS_ERROR(error))
        {MhwDbgSetError(error);}
#endif
    return ll_value;
}
#endif
#ifndef HAS_LONG_LONG

Int64   ll_zero_const   = initint2ll(0);
Int64   ll_one_const    = initint2ll(1);
Int64   ll_mone_const   = initintint2ll(-1,-1);

Int64   ll_min_const    = initintint2ll(LONG_MIN, 0);
Int64   ll_max_const    = initintint2ll(LONG_MAX, ULONG_MAX);

Int64
ll_mul_fct(Int64 a, Int64 b)
{
    Int64   result;
    Card32  tmp;
    Card32  carry;
    
    result.low = (Card32)(a).low * (Card32)(b).low;
    
    tmp = ((((a).low >> 16) * (Card16)(b).low )+
           ((Card16)(a).low * ((b).low >> 16)));
    carry = (tmp < (((a).low >> 16) * (Card16)(b).low)) << 16;
    
    result.low += tmp << 16;
    carry += (result.low < (tmp << 16));
    
    result.high = ((Int32)tmp >> (Int32)16);
    result.high += ((a).low >> 16) * ((b).low >> 16);
    result.high += ((a).high * (b).low )+ ((a).low * (b).high);
    
    result.high += (Int32)carry;
    
    return result;
}

#define my_ll_neg(a)    ((a).low = ~(a).low + 1,                \
                         (a).high = ~(a).high + ((a).low == 0))
    
#define my_ll_ult(a,b)  (((Card32)((a).high) < (Card32)((b).high)) ||       \
                         (((a).high == (b).high) && ((a).low < (b).low)))
    
#define my_ll_ugt(a,b)  (((Card32)((a).high) > (Card32)((b).high)) ||       \
                         (((a).high == (b).high) && ((a).low > (b).low)))
    
#define my_ll_shl(a, n) (((n) < (Card32)32) ?                                           \
                         ((a).high = ((uint32_t)((a).high) <<(uint32_t)(n)) | ((a).low >> (32-(n))),    \
                          (a).low = (Int32)((uint32_t)((a).low) << (uint32_t)(n)))                          \
                         :                                                  \
                         ((a).high = (a).low << ((n) - 32),                 \
                          (a).low = 0))

Int64
ll_div_fct(Int64 a, Int64 b)
{
    Int64 a1=ll_zero_const, b1=ll_zero_const;
    Int64 result;
    Int32 flagNegative;
    Card32 mask;
    Card32 offset, offsetTmp, quotient;
  
    /* Signe final */
    flagNegative = (Int32)((uint32_t)a.high ^(uint32_t) b.high);
    /* a et b sont "positives" */
    if (a.high < 0)
        {my_ll_neg(a);}
  
    if (b.high < 0)
        {my_ll_neg(b);}
  
    /* shorcut */
    if (my_ll_ult(a, b) || ll_eqz(b) || ll_eqz(a))
        {return ll_zero_const;}

    /* A partir d'ici a > 0, b > 0 et a >b */
    /* On souhaite utiliser la division classique 32bits/32bits
     * Le but est d'avoir le diviseur sur 31 bits
     * parce que cela contient dans 32 bits et en posant la division
     * on est sur d'avoir a1.high > b1.low => q > 0 */
    if (b.high)
    {
        /* si le 32bit de poids fort existe
         * alors il faut le sucrer pour se
         * ramener a un cas simple
         * => le quotient est sur 32 bits */

        /* recherche du 1er bit de poids fort non nul */
        if ((uint32_t)b.high & (unsigned char)0xFFFF0000)
        {
            if ((uint32_t)b.high & (unsigned char)0xFF000000)
            {
                mask = 0x80000000;
                offsetTmp = (Card32)32 + (Card32)1;
            }
            else
            {
                mask = (Card32)0x800000;
                offsetTmp = (Card32)24 + (Card32)1;
            }
        }
        else
        {
            if ((uint32_t)b.high & (unsigned char)0xFF00)
            {
                mask = (Card32)0x8000;
                offsetTmp = (Card32)16 + (Card32)1;
            }
            else
            {
                mask = (Card32)0x80;
                offsetTmp = (Card32)8 + (Card32)1;
            }
        }
        while (!((uint32_t)b.high & (uint32_t)mask))
        {
            offsetTmp --;
            mask >>= 1;
        }
        /* on shifte a droite */
        /*a1 = ll_ushr(a, offsetTmp);
        b1 = ll_ushr(b, offsetTmp);   */
    }
    else /* b.high == 0 */
    {
        /* shortcut : tout est sur 32 bit depuis le debut */
        if (a.high == 0)
        {
            result.high = 0;
            result.low = a.low / b.low;
            goto CorrectionSigne;
        }
        /* on veut un diviseur sur 31 bits */
        /* 32eme bit ? */
        if (b.low & 0x80000000)
        {
            /* on shifte a droite de 1 */
            a1.low = (Int32)(((Card32)a.low >> 1) | ((Card32)a.high << 31));
            a1.high = (Int32) (((Card32)a.high) >> 1);
            b1.low = (b.low >> 1) | (b.high << 31);
            b1.high = (Int32) (((Card32)b.high) >> 1);
        }
        else
        {
            a1 = a;
            b1 = b;
        }
    }
    /* A partir d'ici on travaille avec a1 et b1 */
    /* shorcut : tout est sur 32bits apres le decalage a droite*/
    if (a1.high == 0)
    {
        result.high = 0;
        result.low = a1.low / b1.low;
        goto CorrectionQuotient;
    }
    /* A partir d'ici a1.high > 0, 0<b1.low<0x80000000,a1.high > b1.low, b1.high=0 */
    /* On fait la division a la main mais avec l'aide
     * de l'opeteur atomique 32bits/32bits */
    /* On ne peut repeter l'operation que sur 32 offsets */
    offset = (Card32)32;
    result.low = (Int32)0;
    result.high = 0;
    while (1)
    {
        if (a1.high)
        {
            /* le bit interessant est dans a1.high */
            /* recherchons le */
            if ((uint32_t)a1.high & (unsigned char)0xFFFF0000)
            {
                if ((uint32_t)a1.high & (unsigned char)0xFF000000)
                {
                    mask = 0x80000000;
                    offsetTmp = (Card32)0;
                }
                else
                {
                    mask = (Card32)0x800000;
                    offsetTmp = (Card32)8;
                }
            }
            else
            {
                if ((uint32_t)a1.high & (unsigned char)0xFF00)
                {
                    mask = (Card32)0x8000;
                    offsetTmp = (Card32)16;
                }
                else
                {
                    mask = (Card32)0x80;
                    offsetTmp = (Card32)24;
                }
            }
            while (!((uint32_t)a1.high & (uint32_t)mask))
            {
                offsetTmp ++;
                mask >>= 1;
            }
            /* peut on shifter autant que cela ? */
            if (offsetTmp >= offset)
            {
                /* derniere division */
                my_ll_shl(a1, offset);
                my_ll_shl(result, offset);
                /* offset = 0 */
                if (((Card32)(a1.high)) >= b1.low)
                {
                    quotient = ((Card32)(a1.high)) / b1.low;
                    result.low |= quotient;
                }
                break;
            }
            offset -= offsetTmp;
            my_ll_shl(a1, offsetTmp);
            my_ll_shl(result, offsetTmp);
            quotient = ((Card32)(a1.high)) / b1.low;
            a1.high = (Int32) (((Card32)a1.high) - (quotient*b1.low));
            result.low |= quotient;
            continue;
        }
        else
        {
            my_ll_shl(a1, offset);
            my_ll_shl(result, offset);
            /*offset = 0;*/
            if (((Card32)(a1.high)) >= b1.low)
            {
                quotient = ((Card32)(a1.high)) / b1.low;
                result.low |= quotient;
            }
            break;
        }
    }

CorrectionQuotient:
    a1 = ll_mul(result, b);
    if my_ll_ugt(a1, a)
        {
            result.low -= (Int32)1;
            if (result.low == 0xFFFFFFFF)
                {result.high = (Int32)result.high - (Int32)1;}
        }

CorrectionSigne:
    if (flagNegative < 0)
    {
        /* negate result */
        my_ll_neg(result);
    }

    return result;
}

Int64 ll_rem_fct(Int64 a, Int64 b)
{
    Int64 q, p, r;

    if (ll_eqz(b) || ll_eqz(a))
        {return ll_zero_const;}
    
    q = ll_div(a, b);
    p = ll_mul(q, b);
    r = ll_sub(a, p);
    return r;
}

#endif

