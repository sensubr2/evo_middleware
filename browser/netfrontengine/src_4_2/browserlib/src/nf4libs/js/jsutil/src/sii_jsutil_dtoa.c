/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/clib.h>
#include <sii/unicode.h>
#include <sii/jsutil.h>
#include <sii/vocab_jsid.h>


#define jsutil_radix_pow(radix, n) jsFMath_pow((sii_double)(radix), (sii_double)(n))


/**********************
    Related ToNumber()
***********************/

sii_int
jsutil_parseNumber(sii_wchar *in_s, sii_int in_chars, sii_bool *out_neg, sii_double *out_dbl)
{
    /* ECMA262 3rd 9.3.1 ToNumber Applied to the String Type
        Note that *out_dbl may be infinity.

        return : > 0  chars of non-consumption
                 == 0 all chars were consumed
                 < 0  error
    */

    sii_int c;

    /* zap whitespace */
    jsutil_trim_StrWhiteSpaceChar(&in_s, &in_chars);

    /* A StringNumericLiteral that is empty or contains only white space is converted to +0. */
    if (in_chars <= 0) {
        *out_neg = sii_false;
        *out_dbl = 0.0;
        return 0;
    }

    /* A StringNumericLiteral that is decimal may be precceded by + or - to indicate its sign.
        (How is HexIntegerLiteral ? --> It's same as StrDecimalLiteral in Firefox3, maybe not compatible with ECMA262 3rd.) */

    /* check that a StringNumericLiteral is HexIntegerLiteral */
    c = *in_s;
    if (c == '-' || c == '+') {
        if (in_chars >= 3 && *(in_s + 1) == '0') {
            c = *(in_s + 2);
            if (c == 'x' || c == 'X') {
                return jsutil_parseInt(in_s, in_chars, 16, out_neg, out_dbl);
            }
        }
    } else if (in_chars >= 2 && c == '0') {
        c = *(in_s + 1);
        if (c == 'x' || c == 'X') {
            return jsutil_parseInt(in_s, in_chars, 16, out_neg, out_dbl);
        }
    }

    return jsutil_parseFloat(in_s, in_chars, out_neg, out_dbl);
}


/***************************************
    Related parseInt() and parseFloat()
***************************************/

sii_int
jsutil_parseInt(sii_wchar *in_s, sii_int in_chars, sii_int in_radix, sii_bool *out_neg, sii_double *out_dbl)
{
    /* ECMA262 3rd 15.1.2.2 parseInt (string , radix)
        Note that *out_dbl may be infinity.

        return : > 0  chars of non-consumption
                 == 0 all chars were consumed
                 < 0  error
    */

    sii_double dbl;
    sii_int c;
    sii_bool has_digit;

    SII_ASSERT(in_radix == 0 || (2 <= in_radix && in_radix <= 36)); /* ECMA262 15.1.2.2 step7 and step8 */

    /* skip whitespace. ECMA262 3rd 15.1.2.2 step2 */
    jsutil_trim_left_StrWhiteSpaceChar(&in_s, &in_chars);
    /* ECMA262 15.1.2.2 step15 */
    if (in_chars <= 0) {
        return -1; /* error : empty */
    }

    dbl = 0.0;
    has_digit = sii_false;

    /* sign part. ECMA262 3rd 15.1.2.2 step4 and step5 */
    *out_neg = sii_false;
    c = *in_s;
    if (c == '-') {
        *out_neg = sii_true;
        SII_UC_SS_INC(in_s, in_chars);
    } else if (c == '+') {
        SII_UC_SS_INC(in_s, in_chars);
    }
    /* determine radix if in_radix is 0. ECMA262 3rd 15.1.2.2 step7, step11, step12 and step13 */
    if (in_radix == 0) {
        in_radix = 10;
        if (in_chars >= 1 && *in_s == '0') {
            in_radix = 8;
            if (in_chars >= 2) {
                c = *(in_s + 1);
                if (c == 'x' || c == 'X') {
                    in_radix = 16;
                    SII_UC_SS_FORWARD(in_s, in_chars, 2);
                }
            }
        }
    /* skip "0x" or "0X" if in_radix is 16. ECMA262 3rd 15.1.2.2 step9 */
    } else if (in_radix == 16) {
        if (in_chars >= 2 && *in_s == '0') {
            c = *(in_s + 1);
            if (c == 'x' || c == 'X') {
                SII_UC_SS_FORWARD(in_s, in_chars, 2);
            }
        }
    }
    /* ECMA262 15.1.2.2 step14 amd step16 */
    while (in_chars > 0) {
        c = *in_s++;
        if (c < 128) {
            c = sii_uc_ctoi(c);
            if (c < in_radix) {
                dbl = dbl * in_radix + c;
                has_digit = sii_true;
                in_chars--;
                continue;
            }
        }
        break;
    }
    /* ECMA262 15.1.2.2 step15 */
    if (!has_digit) {
        return -1; /* error : empty */
    }
    *out_dbl = dbl;
    return in_chars;
}

sii_int
jsutil_parseFloatX(sii_wchar *in_s, sii_int in_chars, sii_bool in_json, sii_bool *out_neg, sii_double *out_dbl)
{
    /* ECMA262 3rd 15.1.2.3 parseFloat (string)
        ECMA262 3rd 9.3.1 StrDecimalLiteral and A.2 Number Conversions
            [+/-] Decimal . [Decimal] [e [+/-] Decimal]
            [+/-] . Decimal [e [+/-] Decimal]
            [+/-] Decimal [e [+/-] Decimal]
       ECMA262 5th 15.12.2 parse (text [, reviver])
        ECMA262 5th 15.12.1.1 JSONNumber
            [-] DecimalIntegerLiteral [. Decimal] [ e [+/-] Decimal]

        Note that *out_dbl may be infinity.

        return : > 0  chars of non-consumption
                 == 0 all chars were consumed
                 < 0  error
   */

    sii_double dbl, int_mant, frac_mant;
    sii_int expo, int_digits, frac_digits, c, i, n;
    sii_bool expo_neg, has_digit;
    sii_wchar *t;

    /* skip whitespace */
    jsutil_trim_left_StrWhiteSpaceChar(&in_s, &in_chars);
    if (in_chars <= 0) {
        return -1; /* error : StrDecimalLiteral is empty. */
    }

    int_mant = frac_mant = 0.0;
    int_digits = frac_digits = 0;
    expo_neg = sii_false;
    expo = 0;
    has_digit = sii_false;

    /* sign part */
    *out_neg = sii_false;
    c = *in_s;
    if (c == '-') {
        *out_neg = sii_true;
        SII_UC_SS_INC(in_s, in_chars);
    } else if (!in_json && c == '+') {
        SII_UC_SS_INC(in_s, in_chars);
    }
    /* check "Infinity" literal */
    if (!in_json && in_chars >= SII_VCLEN_JSID_Infinity &&
            sii_uc_strncmp(in_s, SII_VCNAM_JSID_Infinity, SII_VCLEN_JSID_Infinity) == 0) {
        *out_dbl = jsFMath_ldexp(1.0, SII_DBL_MAX_EXP); /* Ugh!: Is it always guaranteed to become infinite ? */
        return in_chars - SII_VCLEN_JSID_Infinity;
    }
    /* integer part - zero */
    if (in_json && in_chars > 0) {
        c = *in_s;
        if (c == '0') {
            SII_UC_SS_INC(in_s, in_chars);
            c = *in_s;
            int_digits = 1;
            has_digit = sii_true;
            if (c == '.') {
                SII_UC_SS_INC(in_s, in_chars);
                goto frac_part0;
            } else if (c == 'e' || c == 'E') {
                in_s++;
                goto expo_part0;
            } 
            goto to_double;
        }
    }
    /* integer part */
    while (in_chars > 0) {
        c = *in_s++;
        if (c < 128) {
            if ((i = sii_uc_ctoi(c)) < 10) {
                has_digit = sii_true;
                int_mant = int_mant * 10 + i;
                    /* Ugh!: overflow if digits is more than SII_DBL_MAX_10_EXP */
                int_digits++;
                in_chars--;
                continue;
            } else if (c == '.') {
                in_chars--;
                goto frac_part0;
            } else if (c == 'e' || c == 'E') {
                goto expo_part0;
            }
        }
        goto to_double;
    }
frac_part0: /* fraction part */
    if (in_json) {
        if (!has_digit) {
            return -1; /* JSONNumber requires one or more digits for integer part. */
        }
        if (c == '.') {  /* depends on that the previous character is stored in c */
            has_digit = sii_false;  /* Reset since the fraction part of JSONNumber also requires one or more digits. */
        }
    }
    while (in_chars > 0) {
        c = *in_s++;
        if (c < 128 ) {
            if ((i = sii_uc_ctoi(c)) < 10) {
                has_digit = sii_true;
                /* if remain of fraction part are all '0', ignore them. */
                if (i == 0) {
                    n = in_chars - 1;
                    t = in_s;
                    while (n-- > 0) {
                        c = *t++;
                        if (sii_uc_ctoi(c) != 0) {
                            if (c == 'e' || c == 'E') {
                                in_chars = n + 1;
                                in_s = t;
                                goto expo_part0;
                            }
                            goto frac_part1;
                        }
                    }
                    in_chars = 0;
                    goto to_double;
                }
frac_part1:
                frac_mant = frac_mant * 10 + i;
                    /* Ugh!: overflow if digits is more than SII_DBL_MAX_10_EXP */
                frac_digits++;
                in_chars--;
                continue;
            } else if (c == 'e' || c == 'E') {
                goto expo_part0;
            }
        }
        goto to_double;
    }
expo_part0: /* exponent part */
    if (in_chars >= 3) {
        c = *in_s;
        if (c == '-') {
            c = *(in_s + 1);
            if (c < 128 && sii_uc_ctoi(c) < 10) {
                expo_neg = sii_true;
                in_s++;
                in_chars -= 2;
                goto expo_part1;
            }
        } else if (c == '+') {
            c = *(in_s + 1);
            if (c < 128 && sii_uc_ctoi(c) < 10) {
                in_s++;
                in_chars -= 2;
                goto expo_part1;
            }
        }
    }
    if (in_chars >= 2) {
        c = *in_s;
        if (c < 128 && sii_uc_ctoi(c) < 10) {
            in_chars--;
            goto expo_part1;
        }
    }
    goto to_double;
expo_part1:
    while (in_chars > 0) {
        c = *in_s++;
        if (c < 128 && (i = sii_uc_ctoi(c)) < 10) {
            if (expo <= (SII_INT_MAX - i) / 10) { /* to avoid integer overflow */
                expo = expo * 10 + i;
                in_chars--;
                continue;
            }
        }
        break;
    }
    if (expo_neg) {
        expo = -expo;
    }
to_double: /* combine integer part, fraction part and exponent part to get mathematical value */
    if (!has_digit) {
        return -1; /* error : invalid StrDecimalLiteral */
    }
    if (int_mant > SII_DBL_MAX || frac_mant > SII_DBL_MAX) {
        /* we must avoid "multiplication of zero by infinity" and "addition of infinity by infinity" */
        return -1; /* error : cannot parse StrDecimalLiteral by this function's algorithm */
    }

    /* The following logics are very sensitive to the precision of result */
    if (int_digits + frac_digits <= SII_DBL_DIG && SII_INT_MIN + frac_digits <= expo) {
        dbl = int_mant * jsutil_radix_pow(10, frac_digits) + frac_mant;
        expo -= frac_digits;
    } else {
        dbl = int_mant + frac_mant * jsutil_radix_pow(10, -frac_digits);
    }
    if (expo > SII_DBL_MAX_10_EXP) {
        do {
            expo -= SII_DBL_MAX_10_EXP;
            dbl *= jsutil_radix_pow(10, SII_DBL_MAX_10_EXP);
        } while (expo > SII_DBL_MAX_10_EXP);
    } else if (expo < SII_DBL_MIN_10_EXP) {
        do {
            expo -= SII_DBL_MIN_10_EXP;
            dbl *= jsutil_radix_pow(10, SII_DBL_MIN_10_EXP);
        } while (expo < SII_DBL_MIN_10_EXP);
    }
    *out_dbl = dbl * jsutil_radix_pow(10, expo);

    return in_chars;
}

#ifdef SII_CONFIG_DEBUG
sii_int
jsutil_parseFloat(sii_wchar *in_s, sii_int in_chars, sii_bool *out_neg, sii_double *out_dbl)
{
    return jsutil_parseFloat_(in_s, in_chars, out_neg, out_dbl);
}

sii_int
jsutil_parseJSONNumber(sii_wchar *in_s, sii_int in_chars, sii_bool *out_neg, sii_double *out_dbl)
{
    return jsutil_parseJSONNumber_(in_s, in_chars, out_neg, out_dbl);
}
#endif

/**************************************************************************************************
    Related Number.toString(), Number.toFixed(), Number.toExponential() and Number.toPrecision()
**************************************************************************************************/

#define ESCAPE_FROM_NON_FINITE /* to escape from an infinite loop by somothing bug. */

SII_PRIVATE SII_ROM sii_double cJsutil_LogX2[35] = { /* log2(2) ~ log36(2) */
    1.0,                 0.63092975357145753, 0.5,                 0.43067655807339306, 0.38685280723454163,
    0.35620718710802218, 0.33333333333333333, 0.31546487678572877, 0.3010299956639812,  0.28906482631788788,
    0.27894294565112987, 0.27023815442731974, 0.26264953503719357, 0.2559580248098155,  0.25,
    0.24465054211822604, 0.23981246656813146, 0.23540891336663824, 0.23137821315975915, 0.22767024869695299,
    0.22424382421757544, 0.22106472945750374, 0.21810429198553155, 0.21533827903669653, 0.21274605355336318,
    0.2103099178571525,  0.20801459767650948, 0.20584683246043448, 0.20379504709050619, 0.20184908658209985,
    0.2,                 0.19823986317056053, 0.19656163223282261, 0.19495902189378631, 0.19342640361727081
};

static sii_int
jsutil_mant_str_inc(sii_char *inout_s, sii_int *inout_count, sii_int in_radix)
{
    sii_char *s;
    sii_int cx, c, i;

    SII_ASSERT(*inout_count > 0 && 2 <= in_radix && in_radix <= 36);

    s = inout_s + *inout_count - 1;
    cx = sii_ac_itoc_lower(in_radix - 1);
    while(s >= inout_s) {
        c = *s;
        if (c != cx) {
            i = sii_ac_ctoi(c);
            *s = sii_reint_cast(sii_char, sii_ac_itoc_lower(i + 1));
            *inout_count = s - inout_s + 1;
            return 0; /* not produced a carry */
        }
        s--;
    }
    *inout_s = '1';
    *inout_count = 1;
    return 1; /* produced a carry */
}

static sii_int
jsutil_shortest_dtoa(sii_double in_dbl, sii_int in_radix, sii_char *out_s, sii_int *out_exp)
{
    sii_double mant, epsi, base;
    sii_int i, expo;
    sii_char *s;

    SII_ASSERT(in_dbl >= 0.0 && 2 <= in_radix && in_radix <=36);

    /*
        This function's algorithm bases on "Printing Floating-Point Numbers Quickly and Accurately"
        by Robert G. Burger and R. Kent Dybvig,
        in Proceedings of the SIGPLAN '96 Conference on Programming Language Design and Implementation.

        The maximum size of out_s is SII_DBL_MANT_DIG.
        The return value is number of significant figures.
        There is a virtual decimal point just after out_s[0].
    */

    s = out_s;
    if (in_dbl > 0.0) {
        jsFMath_frexp(in_dbl, &expo);
        if (jsFMath_modf(in_dbl, &mant) > 0.0 || expo > SII_DBL_MANT_DIG) {

            /* Find values such that
                0.5 * 2 ^ expo <= in_dbl < 1.0 * 2 ^ expo
                (epsi is in_dbl's machine epsilon)
            */
            if (expo < SII_DBL_MIN_EXP) {
                i = SII_DBL_MIN_EXP - SII_DBL_MANT_DIG; /* in_dbl is a denormalized number */
            } else {
                i = expo - SII_DBL_MANT_DIG; /* in_dbl is a normalized number */
            }
            epsi = jsFMath_ldexp(1.0, i);
            SII_ASSERT(SII_DBL_MIN_EXP - SII_DBL_MANT_DIG <= expo && expo <= SII_DBL_MAX_EXP);
            SII_ASSERT(epsi > 0.0);

            /* Find values such that
                (mant - epsi) * in_radix ^ expo < in_dbl < (mant + epsi) * in_radix ^ expo
                1.0 <= mant < in_radix
                (epsi is mant's machine epsilon)
            */
            mant = in_dbl;
            /* The following logics are very sensitive to the precision of result */
            if (expo >= 0) {
                if (expo == SII_DBL_MAX_EXP) {
                    expo--; /* To avoid that the result of pow() becomes infinity */
                }
            } else {
                expo--; /* Ugh!: Frecision improves for some reason. Why ? */
            }
            expo = sii_numeric_cast(sii_int, expo * cJsutil_LogX2[in_radix - 2]);
            base = jsutil_radix_pow(in_radix, expo);
            mant /= base;
            epsi /= base;

            SII_ASSERT(0.0 < mant && mant <= SII_DBL_MAX);
#ifdef ESCAPE_FROM_NON_FINITE
            if (!(0.0 < mant && mant <= SII_DBL_MAX)) {
                goto zero_exit;
            }
#endif
            while (mant < 1.0) {
                mant *= in_radix; /* may become in_radix by rounding */
                epsi *= in_radix;
                expo--;
            }
            while (mant >= in_radix) {
                mant /= in_radix;
                epsi /= in_radix;
                expo++;
            }
            if (mant + epsi * 0.5 >= in_radix) {
                mant = 1.0;
                epsi /= in_radix;
                expo++;
            }
            SII_ASSERT(1.0 <= mant && mant < in_radix);

            do {
                i = sii_numeric_cast(sii_int, mant);
                *s++ = sii_reint_cast(sii_char, sii_ac_itoc_lower(i));
                mant -= i;
                mant *= in_radix;
                epsi *= in_radix;
            } while (epsi <= mant && mant <= in_radix - epsi);
            i = s - out_s;
            if (mant >= in_radix / 2)   {
                expo += jsutil_mant_str_inc(out_s, &i, in_radix);
            }
        } else {
            expo = sii_numeric_cast(sii_int, expo * cJsutil_LogX2[in_radix - 2]);
            base = jsutil_radix_pow(in_radix, expo);
            for (;;) {
                i = sii_numeric_cast(sii_int, mant / base);
                if (i < 1) {
                    base /= in_radix;
                    expo--;
                } else if (i >= in_radix) {
                    base *= in_radix;
                    expo++;
                } else {
                    *s++ = sii_reint_cast(sii_char, sii_ac_itoc_lower(i));
                    break;
                }
            }
            for (;;) {
                mant -= base * i;
                if (mant < 1.0) {
                    break;
                }
                base /= in_radix;
                i = sii_numeric_cast(sii_int, mant / base);
                *s++ = sii_reint_cast(sii_char, sii_ac_itoc_lower(i));
            }
            i = s - out_s;
        }
    } else {
#ifdef ESCAPE_FROM_NON_FINITE
zero_exit:
#endif
        *s = '0';
        i = 1;
        expo = 0;
    }
    *out_exp = expo;
    return i;
}

static sii_int
jsutil_nearest_dtoa_prec(sii_double in_dbl, sii_int in_radix, sii_int in_prec, sii_char *out_s, sii_int *out_exp)
{
    sii_double mant, floor_mant, ceil_mant, min_mant, max_mant;
    sii_int i, expo, bias;
    sii_char *s;

    SII_ASSERT(in_dbl >= 0.0 && 2 <= in_radix && in_radix <=36);
    SII_ASSERT(0 < in_prec && jsutil_radix_pow(in_radix, in_prec) <= SII_DBL_MAX);

    /*
        This function's algorithm bases on ECMA262 3rd 15.7.4.6 Step12 and 15.7.4.7 Step15.
        However, some meaningless numbers will be added to the tail when in_prec is higher than the precision
        that sii_double originally has.
        To get a result same as Firefox and Opera, the algorithm of using big-number operation that depended on
        a internal structure of sii_double such as the David M. Gay's code is necessary.

        The size of out_s is in_prec.
        The return value is in_prec.
        There is a virtual decimal point just after out_s[0].
    */

    s = out_s;
    if (in_dbl > 0.0) {
        mant = in_dbl;

        /* min_mant = in_radix ^ (in_prec - 1) , max_mant = in_radix ^ in_prec */
        min_mant = jsutil_radix_pow(in_radix, in_prec - 1);
        max_mant = min_mant * in_radix;

        /* Find values such that
            min_mant <= mant < max_mant
            mant * in_radix ^ (expo - in_prec) = in_dbl
        */
        if (mant < SII_DBL_MIN * min_mant) {
            bias = sii_numeric_cast(sii_int, SII_DBL_MANT_DIG * cJsutil_LogX2[in_radix - 2]) + in_prec;
            mant *= jsutil_radix_pow(in_radix, bias);
        } else {
            bias = 0;
        }
        jsFMath_frexp(mant, &expo);
        expo = sii_numeric_cast(sii_int, expo * cJsutil_LogX2[in_radix - 2]);
        mant *= jsutil_radix_pow(in_radix, in_prec - 1 - expo);
        expo -= bias;

        SII_ASSERT(0.0 < mant && mant <= SII_DBL_MAX);
#ifdef ESCAPE_FROM_NON_FINITE
        if (!(0.0 < mant && mant <= SII_DBL_MAX)) {
            goto zero_exit;
        }
#endif
        while (mant < min_mant) {
            mant *= in_radix; /* may become in_radix by rounding */
            expo--;
        }
        while (mant >= max_mant) {
            mant /= in_radix;
            expo++;
        }

        floor_mant = jsFMath_floor(mant);
        ceil_mant = jsFMath_ceil(mant);
        if (mant - floor_mant < ceil_mant - mant) {
            mant = floor_mant;
        } else {
            mant = ceil_mant;
        }
        if (mant < min_mant) {
            mant = min_mant;
        } else if (mant >= max_mant) {
            mant = min_mant;
            expo++;
        }

        while (in_prec-- > 0) {
            i = sii_numeric_cast(sii_int, mant / min_mant);
            *s++ = sii_reint_cast(sii_char, sii_ac_itoc_lower(i));
            mant -= i * min_mant;
            mant *= in_radix;
        }
    } else {
#ifdef ESCAPE_FROM_NON_FINITE
zero_exit:
#endif
        expo = 0;
        while (in_prec-- > 0) {
            *s++ = '0';
        }
    }
    *out_exp = expo;
    return s - out_s;
}

static sii_int
jsutil_nearest_dtoa_frac(sii_double in_dbl, sii_int in_radix, sii_int in_frac, sii_char *out_s, sii_int *out_point)
{
    sii_double int_part, frac_part, floor_mant, ceil_mant, base;
    sii_int i, expo;
    sii_char *s;

    SII_ASSERT(in_dbl >= 0.0 && 2 <= in_radix && in_radix <=36);
    SII_ASSERT(0 <= in_frac && jsutil_radix_pow(in_radix, in_frac) <= SII_DBL_MAX);

    /*
        This function's algorithm bases on ECMA262 3rd 15.7.4.5 Step10.
        However, some meaningless numbers will be added to the tail when in_frac is higher than the precision
        that sii_double originally has.
        To get a result same as Firefox and Opera, the algorithm of using big-number operation that depended on
        a internal structure of sii_double such as the David M. Gay's code is necessary.

        The size of out_s is digits of in_dbl's integer part digits + in_frac.
        The return value is digits of in_dbl's integer part digits + in_frac.
        There is a virtual decimal point just after out_s[*out_point].
    */

    frac_part = jsFMath_modf(in_dbl, &int_part);
    base = jsutil_radix_pow(in_radix, in_frac);
    if (frac_part > 0.0) {
        frac_part *= base;
        floor_mant = jsFMath_floor(frac_part);
        ceil_mant = jsFMath_ceil(frac_part);
        if (frac_part - floor_mant < ceil_mant - frac_part) {
            frac_part = floor_mant;
        } else {
            frac_part = ceil_mant;
        }
        if (frac_part >= base) {
            int_part += 1.0;
            frac_part = 0.0;
        }
    }
    s = out_s;
    if (int_part > 0.0) {
        i = jsutil_shortest_dtoa(int_part, in_radix, out_s, &expo);
        s += i;
        i = expo + 1 - i;
        while (i-- > 0) {
            *s++ = '0';
        }
    } else {
        *s++ = '0';
    }
    *out_point = s - out_s - 1;
    while (in_frac-- > 0) {
        frac_part *= in_radix;
        i = sii_numeric_cast(sii_int, frac_part / base);
        *s++ = sii_reint_cast(sii_char, sii_ac_itoc_lower(i));
        frac_part -= i * base;
    }
    return s - out_s;
}

sii_int
jsutil_finite_toString(sii_double in_dbl, sii_int in_radix, sii_char *out_s)
{
    /* The maximum size of string buffer
        - 0 . 000...0001
            1 + 1 + 1 + SII_DBL_MANT_DIG - SII_DBL_MIN_EXP = SII_DBL_MANT_DIG - SII_DBL_MIN_EXP + 3 chars
            (e.g. IEEE754 64bit double-precision -5e-324 as radix2)
        - 1 . 2345678901234567e+123
            1 + 1 + 1 + (SII_DBL_DIG + 1) + 1 + 1 + (SII_DBL_MAX_10_EXP's digits) =
                SII_DBL_DIG  + SII_DBL_MAX_10_EXP's digits + 6 chars;
    */

    sii_int expo, n;
    sii_char *s, *t;

    SII_ASSERT(-SII_DBL_MAX <= in_dbl && in_dbl <= SII_DBL_MAX); /* This function not support -Infinity, Infinity or NaN. */

    s = out_s;
    if (in_dbl < 0.0) {
        *s++ = '-';
        in_dbl = -in_dbl;
    }
    n = jsutil_shortest_dtoa(in_dbl, in_radix, s, &expo);
    if (in_radix == 10 && (expo < -6 || expo > 20)) { /* ECMA262 3rd 9.8.1 step9 and step10. e.g. 1.2345e+21 or 1.2345e-7*/
        if (n > 1) {
            s++;
            sii_memmove(s + 1, s, (n - 1) * sii_sizeof(sii_char));
            *s = '.';
        }
        s += n;
        *s++ = 'e';
        if (expo >= 0) {
            *s++ = '+';
        }
        s += sii_ac_format_int_radix10(s, expo);
    } else  if (n <= expo + 1) { /* ECMA262 3rd 9.8.1 step6. e.g 12345  or 1234500 */
        t = s + expo + 1;
        s += n;
        while(s < t) {
            *s++ = '0';
        }
    } else if (expo < 0) { /* ECMA262 3rd 9.8.1 step8. e.g. 0.12345 or 0.0012345 */
        sii_memmove(s + 1 - expo, s, n * sii_sizeof(sii_char));
        *s++ = '0';
        *s++ = '.';
        t = s - expo - 1;
        while (s < t) {
            *s++ = '0';
        }
        s += n;
    } else { /* ECMA262 3rd 9.8.1 step7. e.g. 12.345 */
        sii_memmove(s + expo + 2, s + expo + 1, (n - expo - 1) * sii_sizeof(sii_char));
        *(s + expo + 1) = '.';
        s += n + 1;
    }
    return s - out_s;
}

sii_int
jsutil_finite_toFixed(sii_double in_dbl, sii_int in_frac, sii_char *out_s)
{
    /* The maximum size of string buffer
        - 12345678901234567 . 123...456
            1 + 21 + 1 + in_frac = in_frac + 23 chars;
        - 1 . 2345678901234567e+123
            1 + 1 + 1 + (SII_DBL_DIG + 1) + 1 + 1 + (SII_DBL_MAX_10_EXP's digits) =
                SII_DBL_DIG  + SII_DBL_MAX_10_EXP's digits + 6 chars;
    */

    sii_int point, n;
    sii_char *s;

    SII_ASSERT(-SII_DBL_MAX <= in_dbl && in_dbl <= SII_DBL_MAX); /* This function not support -Infinity, Infinity or NaN. */
    SII_ASSERT(0 <= in_frac && in_frac <= 20); /* ECMA262 3rd 15.7.4.5 step1 and step2. */

    if (in_dbl <= -1.0e+21 || in_dbl >= 1.0e+21) { /* ECMA262 3rd 15.7.4.5 step9. e.g. 1.23e+21 */
        return jsutil_finite_toString(in_dbl, 10, out_s);
    }
    s = out_s;
    if (in_dbl < 0.0) {
        *s++ = '-';
        in_dbl = -in_dbl;
    }
    n = jsutil_nearest_dtoa_frac(in_dbl, 10, in_frac, s, &point);
    s += point + 1;
    n -= point;
    if (n > 1) {
        sii_memmove(s + 1, s, n * sii_sizeof(sii_char));
        *s = '.';
        s += n;
    }
    return s - out_s;
}

sii_int
jsutil_finite_toExponential(sii_double in_dbl, sii_int in_frac, sii_char *out_s)
{
    /* The maximum size of string buffer
        - 1 . 123...456e+123
            1 + 1 + 1 + in_frac + 1 + 1 + (SII_DBL_MAX_10_EXP's digits) =  in_frac + SII_DBL_MAX_10_EXP's digits + 5 chars;
        - 1 . 2345678901234567e+123
            1 + 1 + 1 + (SII_DBL_DIG + 1) + 1 + 1 + (SII_DBL_MAX_10_EXP's digits) =
                SII_DBL_DIG  + SII_DBL_MAX_10_EXP's digits + 6 chars;
    */

    sii_int expo, n;
    sii_char *s;

    SII_ASSERT(-SII_DBL_MAX <= in_dbl && in_dbl <= SII_DBL_MAX); /* This function not support -Infinity, Infinity or NaN. */
    SII_ASSERT(in_frac == -1 || (0 <= in_frac && in_frac <= 20)); /* ECMA262 3rd 15.7.4.6 step9 and step10. */

    s = out_s;
    if (in_dbl < 0.0) {
        *s++ = '-';
        in_dbl = -in_dbl;
    }
    if (in_frac == -1) { /* ECMA262 3rd 15.7.4.6 step9. e.g. 1.23e+45 */
        n = jsutil_shortest_dtoa(in_dbl, 10, s, &expo);
    } else {  /* ECMA262 3rd 15.7.4.6 step11 and step12 . e.g. 1.23000e+45 */
        n = jsutil_nearest_dtoa_prec(in_dbl, 10, in_frac + 1, s, &expo);
    }
    s++;
    if (n > 1) {
        sii_memmove(s + 1, s, (n - 1) * sii_sizeof(sii_char));
        *s = '.';
        s += n;
    }
    *s++ = 'e';
    if (expo >= 0) {
        *s++ = '+';
    }
    s += sii_ac_format_int_radix10(s, expo);
    return s - out_s;
}

sii_int
jsutil_finite_toPrecision(sii_double in_dbl, sii_int in_prec, sii_char *out_s)
{
    /* The maximum size of string buffer
        - 0 . 00000123...456
            1 + 1 + 1 + 5 + in_prec = in_prec + 8 chars;
        - 1 . 2345678901234567e+123
            1 + 1 + 1 + (SII_DBL_DIG + 1) + 1 + 1 + (SII_DBL_MAX_10_EXP's digits) =
                SII_DBL_DIG  + SII_DBL_MAX_10_EXP's digits + 6 chars;
    */

    sii_int expo, n;
    sii_char *s, *t;

    SII_ASSERT(-SII_DBL_MAX <= in_dbl && in_dbl <= SII_DBL_MAX); /* This function not support -Infinity, Infinity or NaN. */
    SII_ASSERT(in_prec == -1 || (1 <= in_prec && in_prec <= 21)); /* ECMA262 3rd 15.7.4.7 step 2. and 10. */

    if (in_prec == -1) { /* ECMA262 3rd 15.7.4.7 step 2. e.g. 1.23e+45 */
        return jsutil_finite_toString(in_dbl, 10, out_s);
    }
    s = out_s;
    if (in_dbl < 0.0) {
        *s++ = '-';
        in_dbl = -in_dbl;
    }
    n = jsutil_nearest_dtoa_prec(in_dbl, 10, in_prec, s, &expo);
    if (expo < -6 || expo >= n) { /* ECMA262 3rd 9.8.1 step17. e.g. 1.23000e+45 */
        s++;
        if (n > 1) {
            sii_memmove(s + 1, s, (n - 1) * sii_sizeof(sii_char));
            *s = '.';
            s += n;
        }
        *s++ = 'e';
        if (expo >= 0) {
            *s++ = '+';
        }
        s += sii_ac_format_int_radix10(s, expo);
    } else  if (expo == n - 1) { /* ECMA262 3rd 9.8.1 step18. e.g 12345000  */
        s += n;
    } else if (expo < 0) { /* ECMA262 3rd 9.8.1 step20. e.g. 0.012345 */
        sii_memmove(s + 1 - expo, s, n * sii_sizeof(sii_char));
        *s++ = '0';
        *s++ = '.';
        t = s - expo - 1;
        while (s < t) {
            *s++ = '0';
        }
        s += n;
    } else { /* ECMA262 3rd 9.8.1 step19. e.g. 12.34500 */
        sii_memmove(s + expo + 2, s + expo + 1, (n - expo + 1) * sii_sizeof(sii_char));
        *(s + expo + 1) = '.';
        t = s + in_prec + 1;
        s += n + 1;
        while(s < t) {
            *s++ = '0';
        }
    }
    return s - out_s;
}


/********************************************
    Related computation of Number.MIN_VALUE
********************************************/

/* Note; Tricks to avoid the various floating point optimizations of compiler are used in the following. */

sii_bool jsutil_is_double_zero(sii_double *in_dbl);

sii_bool
jsutil_is_double_zero(sii_double *in_dbl)
{
    return *in_dbl == 0.0;
}

sii_double
jsutil_compute_Number_MIN_VALUE(void)
{
    sii_double dbl, dbl_div2;

    dbl_div2 = SII_DBL_MIN;
    do {
        dbl = dbl_div2;
        dbl_div2 /= 2.0;
    } while (!jsutil_is_double_zero(&dbl_div2));
    return dbl;
}

