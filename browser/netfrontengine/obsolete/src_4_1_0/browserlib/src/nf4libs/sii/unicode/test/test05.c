/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/unicode.h>

SII_UT_TESTCASE(sii_nil) void
test_uc_ctoi(utFTestFixture *in_fixture)
{
    /*SII_UT_ASSERT(sii_uc_ctoi(-1) >= 36);*/ /*NG:Undefined*/
    SII_UT_ASSERT(sii_uc_ctoi(0x2f) >= 36);
    SII_UT_ASSERT(sii_uc_ctoi('0') == 0);
    SII_UT_ASSERT(sii_uc_ctoi('9') == 9);
    SII_UT_ASSERT(sii_uc_ctoi(0x3a) >= 36);
    SII_UT_ASSERT(sii_uc_ctoi(0x40) >= 36);
    SII_UT_ASSERT(sii_uc_ctoi('A') == 10);
    SII_UT_ASSERT(sii_uc_ctoi('Z') == 35);
    SII_UT_ASSERT(sii_uc_ctoi(0x5b) >= 36);
    SII_UT_ASSERT(sii_uc_ctoi(0x60) >= 36);
    SII_UT_ASSERT(sii_uc_ctoi('a') == 10);
    SII_UT_ASSERT(sii_uc_ctoi('z') == 35);
    SII_UT_ASSERT(sii_uc_ctoi(0x7b) >= 36);
    /*SII_UT_ASSERT(sii_uc_ctoi(0x80) >= 36);*/ /*NG:Undefined*/
}

SII_UT_TESTCASE(sii_nil) void
test_uc_itoc(utFTestFixture *in_fixture)
{
    /*SII_UT_ASSERT(sii_uc_itoc_lower(-1) == ??);*/ /*NG*/
    SII_UT_ASSERT(sii_uc_itoc_lower(0) == '0');
    SII_UT_ASSERT(sii_uc_itoc_lower(9) == '9');
    SII_UT_ASSERT(sii_uc_itoc_lower(10) == 'a');
    SII_UT_ASSERT(sii_uc_itoc_lower(35) == 'z');
    /*SII_UT_ASSERT(sii_uc_itoc_lower(36) == ??);*/ /*NG*/

    /*SII_UT_ASSERT(sii_uc_itoc_upper(-1) == ??);*/ /*NG*/
    SII_UT_ASSERT(sii_uc_itoc_upper(0) == '0');
    SII_UT_ASSERT(sii_uc_itoc_upper(9) == '9');
    SII_UT_ASSERT(sii_uc_itoc_upper(10) == 'A');
    SII_UT_ASSERT(sii_uc_itoc_upper(35) == 'Z');
    /*SII_UT_ASSERT(sii_uc_itoc_upper(36) == ??);*/ /*NG*/
}


SII_UT_TESTCASE(sii_nil) void
test_uc_itoc_format_int(utFTestFixture *in_fixture)
{
    sii_int digits;
    sii_wchar s[1024];
    sii_wchar s_zero[] = {'0'};

    {
        /* radix 2 */
        sii_wchar s_int_min[] = {'-','1','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0'};
        sii_wchar s_minus_123[] = {'-','1','1','1','1','0','1','1'};
        sii_wchar s_plus_123[] = {'1','1','1','1','0','1','1'};
        sii_wchar s_int_max[] = {'1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1'};

        digits = sii_uc_format_int(s, SII_INT_MIN, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_min, SII_ARRAYSIZE(s_int_min)));

        digits = sii_uc_format_int(s, -123, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_minus_123, SII_ARRAYSIZE(s_minus_123)));

        digits = sii_uc_format_int(s, 0, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_int(s, 123, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123, SII_ARRAYSIZE(s_plus_123)));

        digits = sii_uc_format_int(s, SII_INT_MAX, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_max, SII_ARRAYSIZE(s_int_max)));
    }

    {
        /* radix 10 */
        sii_wchar s_int_min[] = {'-','2','1','4','7','4','8','3','6','4','8'};
        sii_wchar s_minus_123[] = {'-','1','2','3'};
        sii_wchar s_plus_123[] = {'1','2','3'};
        sii_wchar s_int_max[] = {'2','1','4','7','4','8','3','6','4','7'};

        digits = sii_uc_format_int_radix10(s, SII_INT_MIN);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_min, SII_ARRAYSIZE(s_int_min)));

        digits = sii_uc_format_int_radix10(s, -123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_minus_123, SII_ARRAYSIZE(s_minus_123)));

        digits = sii_uc_format_int_radix10(s, 0);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_int_radix10(s, 123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123, SII_ARRAYSIZE(s_plus_123)));

        digits = sii_uc_format_int_radix10(s, SII_INT_MAX);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_max, SII_ARRAYSIZE(s_int_max)));
    }

    {
        /* radix 16 */
        sii_wchar s_int_min[] = {'-','8','0','0','0','0','0','0','0'};
        sii_wchar s_minus_123_lower[] = {'-','7','b'};
        sii_wchar s_minus_123_upper[] = {'-','7','B'};
        sii_wchar s_plus_123_lower[] = {'7','b'};
        sii_wchar s_plus_123_upper[] = {'7','B'};
        sii_wchar s_int_max_lower[] = {'7','f','f','f','f','f','f','f'};
        sii_wchar s_int_max_upper[] = {'7','F','F','F','F','F','F','F'};

        digits = sii_uc_format_int_radix16_lower(s, SII_INT_MIN);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_min, SII_ARRAYSIZE(s_int_min)));
        digits = sii_uc_format_int_radix16_upper(s, SII_INT_MIN);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_min, SII_ARRAYSIZE(s_int_min)));

        digits = sii_uc_format_int_radix16_lower(s, -123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_minus_123_lower, SII_ARRAYSIZE(s_minus_123_lower)));
        digits = sii_uc_format_int_radix16_upper(s, -123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_minus_123_upper, SII_ARRAYSIZE(s_minus_123_upper)));

        digits = sii_uc_format_int_radix16_lower(s, 0);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));
        digits = sii_uc_format_int_radix16_upper(s, 0);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_int_radix16_lower(s, 123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_lower, SII_ARRAYSIZE(s_plus_123_lower)));
        digits = sii_uc_format_int_radix16_upper(s, 123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_upper, SII_ARRAYSIZE(s_plus_123_upper)));

        digits = sii_uc_format_int_radix16_lower(s, SII_INT_MAX);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_max_lower, SII_ARRAYSIZE(s_int_max_lower)));
        digits = sii_uc_format_int_radix16_upper(s, SII_INT_MAX);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_max_upper, SII_ARRAYSIZE(s_int_max_upper)));
    }

    {
        /* radix 36 */
        sii_wchar s_int_min_lower[] = {'-','z','i','k','0','z','k'};
        sii_wchar s_int_min_upper[] = {'-','Z','I','K','0','Z','K'};
        sii_wchar s_minus_123_lower[] = {'-','3','f'};
        sii_wchar s_minus_123_upper[] = {'-','3','F'};
        sii_wchar s_plus_123_lower[] = {'3','f'};
        sii_wchar s_plus_123_upper[] = {'3','F'};
        sii_wchar s_int_max_lower[] = {'z','i','k','0','z','j'};
        sii_wchar s_int_max_upper[] = {'Z','I','K','0','Z','J'};

        digits = sii_uc_format_int(s, SII_INT_MIN, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_min_lower, SII_ARRAYSIZE(s_int_min_lower)));
        digits = sii_uc_format_int(s, SII_INT_MIN, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_min_upper, SII_ARRAYSIZE(s_int_min_upper)));

        digits = sii_uc_format_int(s, -123, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_minus_123_lower, SII_ARRAYSIZE(s_minus_123_lower)));
        digits = sii_uc_format_int(s, -123, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_minus_123_upper, SII_ARRAYSIZE(s_minus_123_upper)));

        digits = sii_uc_format_int(s, 0, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));
        digits = sii_uc_format_int(s, 0, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_int(s, 123, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_lower, SII_ARRAYSIZE(s_plus_123_lower)));
        digits = sii_uc_format_int(s, 123, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_upper, SII_ARRAYSIZE(s_plus_123_upper)));

        digits = sii_uc_format_int(s, SII_INT_MAX, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_max_lower, SII_ARRAYSIZE(s_int_max_lower)));
        digits = sii_uc_format_int(s, SII_INT_MAX, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_int_max_upper, SII_ARRAYSIZE(s_int_max_upper)));
    }
}

SII_UT_TESTCASE(sii_nil) void
test_uc_itoc_format_word(utFTestFixture *in_fixture)
{
    sii_int digits;
    sii_wchar s[1024];
    sii_wchar s_zero[] = {'0'};

    {
        /* radix 2 */
        sii_wchar s_plus_123[] = {'1','1','1','1','0','1','1'};
        sii_wchar s_word_max[] = {'1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1','1'};

        digits = sii_uc_format_word(s, 0, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_word(s, 123, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123, SII_ARRAYSIZE(s_plus_123)));

        digits = sii_uc_format_word(s, SII_WORD_MAX, 2, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_word_max, SII_ARRAYSIZE(s_word_max)));
    }

    {
        /* radix 10 */
        sii_wchar s_plus_123[] = {'1','2','3'};
        sii_wchar s_word_max[] = {'4','2','9','4','9','6','7','2','9','5'};

        digits = sii_uc_format_word_radix10(s, 0);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_word_radix10(s, 123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123, SII_ARRAYSIZE(s_plus_123)));

        digits = sii_uc_format_word_radix10(s, SII_WORD_MAX);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_word_max, SII_ARRAYSIZE(s_word_max)));
    }

    {
        /* radix 16 */
        sii_wchar s_plus_123_lower[] = {'7','b'};
        sii_wchar s_plus_123_upper[] = {'7','B'};
        sii_wchar s_word_max_lower[] = {'f','f','f','f','f','f','f','f'};
        sii_wchar s_word_max_upper[] = {'F','F','F','F','F','F','F','F'};

        digits = sii_uc_format_word_radix16_lower(s, 0);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));
        digits = sii_uc_format_word_radix16_upper(s, 0);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_word_radix16_lower(s, 123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_lower, SII_ARRAYSIZE(s_plus_123_lower)));
        digits = sii_uc_format_word_radix16_upper(s, 123);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_upper, SII_ARRAYSIZE(s_plus_123_upper)));

        digits = sii_uc_format_word_radix16_lower(s, SII_WORD_MAX);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_word_max_lower, SII_ARRAYSIZE(s_word_max_lower)));
        digits = sii_uc_format_word_radix16_upper(s, SII_WORD_MAX);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_word_max_upper, SII_ARRAYSIZE(s_word_max_upper)));
    }

    {
        /* radix 36 */
        sii_wchar s_plus_123_lower[] = {'3','f'};
        sii_wchar s_plus_123_upper[] = {'3','F'};
        sii_wchar s_word_max_lower[] = {'1','z','1','4','1','z','3'};
        sii_wchar s_word_max_upper[] = {'1','Z','1','4','1','Z','3'};

        digits = sii_uc_format_word(s, 0, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));
        digits = sii_uc_format_word(s, 0, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_zero, SII_ARRAYSIZE(s_zero)));

        digits = sii_uc_format_word(s, 123, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_lower, SII_ARRAYSIZE(s_plus_123_lower)));
        digits = sii_uc_format_word(s, 123, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_plus_123_upper, SII_ARRAYSIZE(s_plus_123_upper)));

        digits = sii_uc_format_word(s, SII_WORD_MAX, 36, sii_false);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_word_max_lower, SII_ARRAYSIZE(s_word_max_lower)));
        digits = sii_uc_format_word(s, SII_WORD_MAX, 36, sii_true);
        SII_UT_ASSERT(sii_uc_ss_streq_ss(s, digits, s_word_max_upper, SII_ARRAYSIZE(s_word_max_upper)));
    }
}
