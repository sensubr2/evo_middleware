/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/datetime.h>

static void
test_00(void)
{
    FDateTime dt;
    sii_tm_struct tm;
    sii_wchar f[] = {'%','a',',',' ','%','d',' ','%','b',' ','%','Y',' ','%','H',':','%','M',':','%','S','.','%','F','\0'};
    sii_wchar s[100];

    FDateTime_CurrentDateTime(&dt);
    FDateTime_RegionTmStruct(&dt, &tm);
    FDateTime_Format(s, SII_ARRAYSIZE(s) - 1, f, &tm);
    SII_DP(("%w\n", s));
}

static void
test_01(void)
{
    FDateTime dt0, dt1;
    sii_tm_struct tm;
    sii_int i;

    /* current date-time */
    SII_UT_ASSERT(FDateTime_CurrentDateTime(&dt0));
    SII_UT_ASSERT(0 <= dt0.fMsec && dt0.fMsec < 24 * 60 * 60 * 1000 - 1);

    /* time-zone offset */
    i = FDateTime_TZOffset();
    SII_UT_ASSERT(-(14 * 60) <= i && i <= (12 * 60));
        /* UTC+14 : Line Islands, Republic of Kiribati */
        /* UTC-12 : Baker Island, U.S. */

    /* UTCTmStruct, RegionTmStruct */
    dt0.fDay = dt0.fMsec = 0;
    FDateTime_UTCTmStruct(&dt0, &tm);
    SII_UT_ASSERT(tm.fYear == 1970 && tm.fMon == 0 && tm.fMday == 1);
    SII_UT_ASSERT(tm.fWday == 4 && tm.fYday == 0);
    SII_UT_ASSERT(tm.fHour == 0 && tm.fMin == 0 && tm.fSec == 0 && tm.fMsec == 0);
    FDateTime_RegionTmStruct(&dt0, &tm);
    i = FDateTime_TZOffset();
    if (i <= 0) {
        SII_UT_ASSERT(tm.fYear == 1970 && tm.fMon == 0 && tm.fMday == 1);
        SII_UT_ASSERT(tm.fWday == 4 && tm.fYday == 0);
        SII_UT_ASSERT(tm.fHour == -i / 60 && tm.fMin == -i % 60 && tm.fSec == 0 && tm.fMsec == 0);
    } else {
        SII_UT_ASSERT(tm.fYear == 1969 && tm.fMon == 11 && tm.fMday == 31);
        SII_UT_ASSERT(tm.fWday == 3 && tm.fYday == 364);
        SII_UT_ASSERT(tm.fHour == 23 - i / 60 && tm.fMin == 60 - i % 60 && tm.fSec == 0 && tm.fMsec == 0);
    }

    /* UTCDateTime, RegionDateTime */
    tm.fYear = 1970; tm.fMon = 0; tm.fMday = 1; tm.fHour = 0; tm.fMin = 0; tm.fSec = 0; tm.fMsec = 0;
    FDateTime_UTCDateTime(&dt0, &tm);
    SII_UT_ASSERT(dt0.fDay == 0 && dt0.fMsec == 0);
    FDateTime_RegionDateTime(&dt0, &tm);
    i = FDateTime_TZOffset();
    if (i <= 0) {
        SII_UT_ASSERT(dt0.fDay == -1 && dt0.fMsec == (24 * 60 + i) * 60 * 1000);
    } else {
        SII_UT_ASSERT(dt0.fDay == 0 && dt0.fMsec == i * 60 * 1000);
    }

    /* Cmp */
    dt0.fDay = 0; dt0.fMsec = 0;
    dt1.fDay = 0; dt1.fMsec = 0;
    SII_UT_ASSERT(!FDateTime_CmpLessThan(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpGreaterThan(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpLessThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpGreaterThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpEqual(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpNotEqual(&dt0, &dt1));
    dt0.fDay = 0; dt0.fMsec = 0;
    dt1.fDay = 0; dt1.fMsec = 1;
    SII_UT_ASSERT(FDateTime_CmpLessThan(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpGreaterThan(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpLessThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpGreaterThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpNotEqual(&dt0, &dt1));
    dt0.fDay = 0; dt0.fMsec = 0;
    dt1.fDay = 1; dt1.fMsec = 0;
    SII_UT_ASSERT(FDateTime_CmpLessThan(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpGreaterThan(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpLessThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpGreaterThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpNotEqual(&dt0, &dt1));
    dt0.fDay = 0; dt0.fMsec = 1;
    dt1.fDay = 0; dt1.fMsec = 0;
    SII_UT_ASSERT(!FDateTime_CmpLessThan(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpGreaterThan(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpLessThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpGreaterThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpNotEqual(&dt0, &dt1));
    dt0.fDay = 1; dt0.fMsec = 0;
    dt1.fDay = 0; dt1.fMsec = 0;
    SII_UT_ASSERT(!FDateTime_CmpLessThan(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpGreaterThan(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpLessThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpGreaterThanEqual(&dt0, &dt1));
    SII_UT_ASSERT(!FDateTime_CmpEqual(&dt0, &dt1));
    SII_UT_ASSERT(FDateTime_CmpNotEqual(&dt0, &dt1));

    /* OffsetSec */
    dt0.fDay = 0; dt0.fMsec = 0;
    FDateTime_OffsetSec(&dt0, 1);
    SII_UT_ASSERT(dt0.fDay == 0 && dt0.fMsec == 1 * 1000);
    dt0.fDay = 0; dt0.fMsec = 0;
    FDateTime_OffsetSec(&dt0, -1);
    SII_UT_ASSERT(dt0.fDay == -1 && dt0.fMsec == (24 * 60 * 60 - 1) * 1000);
    dt0.fDay = 0; dt0.fMsec = 0;
    FDateTime_OffsetSec(&dt0, 24 * 60 * 60 + 1);
    SII_UT_ASSERT(dt0.fDay == 1 && dt0.fMsec == 1 * 1000);
    dt0.fDay = 0; dt0.fMsec = 0;
    FDateTime_OffsetSec(&dt0, -(24 * 60 * 60 + 1));
    SII_UT_ASSERT(dt0.fDay == -2 && dt0.fMsec == (24 * 60 * 60 - 1) * 1000);

    /* DiffSec */
    dt0.fDay = 0; dt0.fMsec = 999;
    dt1.fDay = 0; dt1.fMsec = 0;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == 0);
    dt0.fDay = 0; dt0.fMsec = 0;
    dt1.fDay = 0; dt1.fMsec = 999;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == 0);
    dt0.fDay = 0; dt0.fMsec = 1999;
    dt1.fDay = 0; dt1.fMsec = 0;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == 1);
    dt0.fDay = 0; dt0.fMsec = 0;
    dt1.fDay = 0; dt1.fMsec = 1999;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == -1);
    dt0.fDay = 1; dt0.fMsec = 999;
    dt1.fDay = 0; dt1.fMsec = 0;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == 24 * 60 * 60);
    dt0.fDay = 0; dt0.fMsec = 0;
    dt1.fDay = 1; dt1.fMsec = 999;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == -24 * 60 * 60);
    dt0.fDay = 1; dt0.fMsec = 1999;
    dt1.fDay = 0; dt1.fMsec = 0;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == 24 * 60 * 60 + 1);
    dt0.fDay = 0; dt0.fMsec = 0;
    dt1.fDay = 1; dt1.fMsec = 1999;
    i = FDateTime_DiffSec(&dt0, &dt1);
    SII_UT_ASSERT(i == -24 * 60 * 60 - 1);
}

static sii_bool
check_parse(sii_char *in_s, sii_int in_flag, sii_int in_day, sii_int in_msec, sii_bool in_error)
{
    FDateTime dt;
    sii_wchar s[100];
    sii_int i;
    sii_bool b;

    for (i = 0; in_s[i] != '\0'; i++) {
        s[i] = in_s[i];
    }
    b = FDateTime_Parse(&dt, s, i, in_flag);
    if (in_error) {
        return (sii_bool)!b;
    } else {
        return (sii_bool)(dt.fDay == in_day && dt.fMsec == in_msec);
    }
}

static void
test_02(void)
{
    /* 1994-02-17T10:03:55Z --> FDateTime.fDay=8813, FDateTime.fMsec=36235000 */

    sii_char *s[] = {
        SII_T("17-Feb-94 10:03:55"),   /* rfc850 old HTTP format */
        SII_T("94/2/17 10:03:55"),     /* ??? (Year should be beyond 70.) */
        SII_T("94/Feb/17 10:03:55"),   /* ??? (Year should be beyond 70.) */
        SII_T("2/17/94 10:03:55"),     /* ??? */
        SII_T("Feb/17/94 10:03:55"),   /* ??? */
        SII_T("94 Feb 17 10:03:55"),   /* ??? (Year should be beyond 70.) */
        SII_T("Feb 17 10:03:55 1994"), /* ctime, asctime format */
        SII_T("17 Feb 1994 10:03:55"), /* rfc1123 HTTP format */
        SII_T("19940217T100355"),      /* ISO8601 compact format */
        SII_T("1994-02-17T10:03:55"),  /* ISO8601 format compatible with W3C DTF and rfc3339 */
        SII_T("1994-02-17 10:03:55"),  /* another rfc3339 format */
        SII_T("1994-Feb-17 10:03:55"), /* ??? */
        SII_T("94 Feb 10:03:55 17"),   /* broken ??? (Year should be beyond 70.) */
        SII_T("94 10:03:55 Feb 17"),   /* broken ??? (Year should be beyond 70.) */
        SII_T("10:03:55 94 Feb 17"),   /* broken ??? (Year should be beyond 70.) */
        SII_T("Feb 17 1994 10:03:55"), /* broken ctime, asctime format */
        SII_T("Feb 10:03:55 17 1994"), /* broken ctime, asctime format */
        SII_T("10:03:55 Feb 17 1994"), /* broken ctime, asctime format */
        SII_T("17 Feb 10:03:55 1994"), /* broken rfc1123 HTTP format */
        SII_T("17 10:03:55 Feb 1994"), /* broken rfc1123 HTTP format */
        SII_T("10:03:55 17 Feb 1994")  /* broken rfc1123 HTTP format */
    };
    sii_int i;

    for (i = 0; i < SII_ARRAYSIZE(s); i++) {
        SII_UT_ASSERT(check_parse(s[i], FDateTime_TZ_AS_UTC | FDateTime_YEAR_CORRECT_STATIC,
            8813, 36235000, sii_false));
    }
}

static void
test_03(void)
{
    /* comment */
    {
        sii_char s[] = "17 Feb 1994(comment(Jan))10:03:55";
        SII_UT_ASSERT(check_parse(s, FDateTime_TZ_AS_UTC | FDateTime_YEAR_CORRECT_STATIC,
            8813, 36235000, sii_false));
    }
    /* correct year (Note; Validity of this test is from 2008 years to 2099 years.) */
    {
        sii_char s[] = "17 Feb 27 10:03:55";
        SII_UT_ASSERT(check_parse(s, FDateTime_TZ_AS_UTC,
            -709619, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s, FDateTime_TZ_AS_UTC | FDateTime_YEAR_CORRECT_STATIC,
            -15659, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s, FDateTime_TZ_AS_UTC | FDateTime_YEAR_CORRECT_DYNAMIC,
            20866, 36235000, sii_false));
    }
    /* correct time-zone */
    {
        sii_int i;
        sii_char s[] = "17 Feb 1994 00:00:00";
        SII_UT_ASSERT(check_parse(s, FDateTime_TZ_AS_UTC,
            8813, 0, sii_false));
        i = FDateTime_TZOffset() * 60 * 1000;
        if (i <= 0) {
            SII_UT_ASSERT(check_parse(s, 0,
            8812, 24 * 60 * 60 * 1000 + i, sii_false));
        } else {
            SII_UT_ASSERT(check_parse(s, 0,
            8813, i, sii_false));
        }
    }
    /* time-zone offset */
    {
        sii_char s0[] = "17 Feb 1994 10:03:55 +0130";
        sii_char s1[] = "17 Feb 1994 10:03:55 -0130";
        sii_char s2[] = "17 Feb 1994 10:03:55 +01:30";
        sii_char s3[] = "17 Feb 1994 10:03:55 -01:30";
        sii_char s4[] = "17 Feb 1994 10:03:55 +01";
        sii_char s5[] = "17 Feb 1994 10:03:55 -01";
        sii_char s6[] = "17 Feb 1994 10:03:55 GMT+0130";
        sii_char s7[] = "17 Feb 1994 10:03:55 UT+0130";
        sii_char s8[] = "17 Feb 1994 10:03:55 UTC+0130";
        SII_UT_ASSERT(check_parse(s0, 0,
            8813, 36235000 - (60 + 30) * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s1, 0,
            8813, 36235000 + (60 + 30) * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s2, 0,
            8813, 36235000 - (60 + 30) * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s3, 0,
            8813, 36235000 + (60 + 30) * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s4, 0,
            8813, 36235000 - 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s5, 0,
            8813, 36235000 + 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s6, 0,
            8813, 36235000 - (60 + 30) * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s7, 0,
            8813, 36235000 - (60 + 30) * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s8, 0,
            8813, 36235000 - (60 + 30) * 60 * 1000, sii_false));
    }
    /* time-zone area */
    {
        sii_char s0[] = "17 Feb 1994 10:03:55 GMT";
        sii_char s1[] = "17 Feb 1994 10:03:55 UT";
        sii_char s2[] = "17 Feb 1994 10:03:55 UTC";
        sii_char s3[] = "17 Feb 1994 10:03:55 EST";
        sii_char s4[] = "17 Feb 1994 10:03:55 EDT";
        sii_char s5[] = "17 Feb 1994 10:03:55 CST";
        sii_char s6[] = "17 Feb 1994 10:03:55 CDT";
        sii_char s7[] = "17 Feb 1994 10:03:55 MST";
        sii_char s8[] = "17 Feb 1994 10:03:55 MDT";
        sii_char s9[] = "17 Feb 1994 10:03:55 PST";
        sii_char s10[] = "17 Feb 1994 10:03:55 PDT";
        sii_char s11[] = "17 Feb 1994 10:03:55 JST";
        SII_UT_ASSERT(check_parse(s0, 0,
            8813, 36235000 - 0 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s1, 0,
            8813, 36235000 - 0 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s2, 0,
            8813, 36235000 - 0 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s3, 0,
            8813, 36235000 + 5 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s4, 0,
            8813, 36235000 + 4 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s5, 0,
            8813, 36235000 + 6 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s6, 0,
            8813, 36235000 + 5 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s7, 0,
            8813, 36235000 + 7 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s8, 0,
            8813, 36235000 + 6 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s9, 0,
            8813, 36235000 + 8 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s10, 0,
            8813, 36235000 + 7 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s11, 0,
            8813, 36235000 - 9 * 60 * 60 * 1000, sii_false));
    }
    /* omissions */
    {
        sii_char s0[] = "17 Feb 1994 10:03";
        sii_char s1[] = "17 Feb 1994 10";
        sii_char s2[] = "17 Feb 1994";
        sii_char s3[] = "17 Feb";
        sii_char s4[] = "10:03:55";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            8813, 36235000 - 55 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC,
            0, 0, sii_true));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC,
            8813, 0, sii_false));
        SII_UT_ASSERT(check_parse(s3, FDateTime_TZ_AS_UTC,
            0, 0, sii_true));
        SII_UT_ASSERT(check_parse(s4, FDateTime_TZ_AS_UTC,
            0, 0, sii_true));
    }
    /* months */
    {
        sii_char s0[] = "17 Jan 1994 10:03:55";
        sii_char s1[] = "17 January 1994 10:03:55";
        sii_char s2[] = "17 Feb 1994 10:03:55";
        sii_char s3[] = "17 February 1994 10:03:55";
        sii_char s4[] = "17 Mar 1994 10:03:55";
        sii_char s5[] = "17 March 1994 10:03:55";
        sii_char s6[] = "17 Apr 1994 10:03:55";
        sii_char s7[] = "17 April 1994 10:03:55";
        sii_char s8[] = "17 May 1994 10:03:55";
        sii_char s9[] = "17 Jun 1994 10:03:55";
        sii_char s10[] = "17 June 1994 10:03:55";
        sii_char s11[] = "17 Jul 1994 10:03:55";
        sii_char s12[] = "17 July 1994 10:03:55";
        sii_char s13[] = "17 Aug 1994 10:03:55";
        sii_char s14[] = "17 August 1994 10:03:55";
        sii_char s15[] = "17 Sep 1994 10:03:55";
        sii_char s16[] = "17 September 1994 10:03:55";
        sii_char s17[] = "17 Oct 1994 10:03:55";
        sii_char s18[] = "17 October 1994 10:03:55";
        sii_char s19[] = "17 Nov 1994 10:03:55";
        sii_char s20[] = "17 November 1994 10:03:55";
        sii_char s21[] = "17 Dec 1994 10:03:55";
        sii_char s22[] = "17 December 1994 10:03:55";
        sii_char s23[] = "17 Ju 1994 10:03:55"; /* Javascript's compatibility of IE and Firefox */
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            8782, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC,
            8782, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s3, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s4, FDateTime_TZ_AS_UTC,
            8841, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s5, FDateTime_TZ_AS_UTC,
            8841, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s6, FDateTime_TZ_AS_UTC,
            8872, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s7, FDateTime_TZ_AS_UTC,
            8872, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s8, FDateTime_TZ_AS_UTC,
            8902, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s9, FDateTime_TZ_AS_UTC,
            8933, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s10, FDateTime_TZ_AS_UTC,
            8933, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s11, FDateTime_TZ_AS_UTC,
            8963, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s12, FDateTime_TZ_AS_UTC,
            8963, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s13, FDateTime_TZ_AS_UTC,
            8994, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s14, FDateTime_TZ_AS_UTC,
            8994, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s15, FDateTime_TZ_AS_UTC,
            9025, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s16, FDateTime_TZ_AS_UTC,
            9025, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s17, FDateTime_TZ_AS_UTC,
            9055, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s18, FDateTime_TZ_AS_UTC,
            9055, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s19, FDateTime_TZ_AS_UTC,
            9086, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s20, FDateTime_TZ_AS_UTC,
            9086, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s21, FDateTime_TZ_AS_UTC,
            9116, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s22, FDateTime_TZ_AS_UTC,
            9116, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s23, FDateTime_TZ_AS_UTC,
            8963, 36235000, sii_false));
    }
    /* AM/PM */
    {
        sii_char s0[] = "17 Feb 1994 10:03:55 AM";
        sii_char s1[] = "17 Feb 1994 10:03:55 A.M.";
        sii_char s2[] = "17 Feb 1994 10:03:55 PM";
        sii_char s3[] = "17 Feb 1994 10:03:55 P.M.";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 12 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s3, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 12 * 60 * 60 * 1000, sii_false));
    }
    /* AM/PM */ /* The followings are same as Firefox behavior */
    {
        sii_char s0[] = "1/1/1999 12:00:00 AM";
        sii_char s1[] = "1/1/1999 12:00:00 PM";
        sii_char s2[] = "1/1/1999 12:00:01 AM";
        sii_char s3[] = "1/1/1999 12:00:01 PM";
        sii_char s4[] = "1/1/1999 12:01:00 AM";
        sii_char s5[] = "1/1/1999 12:01:00 PM";
        sii_char s6[] = "1/1/1999 13:00:00 AM";
        sii_char s7[] = "1/1/1999 13:00:00 PM";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            10592, 0, sii_false));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC,
            10592, 12 * 60 * 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC,
            10592, 1000, sii_false));
        SII_UT_ASSERT(check_parse(s3, FDateTime_TZ_AS_UTC,
            10592, 12 * 60 * 60 * 1000 + 1000, sii_false));
        SII_UT_ASSERT(check_parse(s4, FDateTime_TZ_AS_UTC,
            10592, 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s5, FDateTime_TZ_AS_UTC,
            10592, 12 * 60 * 60 * 1000 + 60 * 1000, sii_false));
        SII_UT_ASSERT(check_parse(s6, FDateTime_TZ_AS_UTC,
            0, 0, sii_true));
        SII_UT_ASSERT(check_parse(s7, FDateTime_TZ_AS_UTC,
            0, 0, sii_true));
    }
    /* BC/AD */
    {
        sii_char s0[] = "17 Feb 1994 10:03:55 AD";
        sii_char s1[] = "17 Feb 1994 10:03:55 A.D.";
        sii_char s2[] = "17 Feb 1994 10:03:55 BC";
        sii_char s3[] = "17 Feb 1994 10:03:55 B.C.";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC,
            -1447409, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s3, FDateTime_TZ_AS_UTC,
            -1447409, 36235000, sii_false));
    }
    /* msec */
    {
        sii_char s0[] = "17 Feb 1994 10:03:55.0";
        sii_char s1[] = "17 Feb 1994 10:03:55.3";
        sii_char s2[] = "17 Feb 1994 10:03:55.34";
        sii_char s3[] = "17 Feb 1994 10:03:55.345";
        sii_char s4[] = "17 Feb 1994 10:03:55.3456";
        sii_char s5[] = "19940217T100355.0";
        sii_char s6[] = "19940217T100355.3";
        sii_char s7[] = "19940217T100355.34";
        sii_char s8[] = "19940217T100355.345";
        sii_char s9[] = "19940217T100355.3456";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 300, sii_false));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 340, sii_false));
        SII_UT_ASSERT(check_parse(s3, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 345, sii_false));
        SII_UT_ASSERT(check_parse(s4, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 345, sii_false));
        SII_UT_ASSERT(check_parse(s5, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s6, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 300, sii_false));
        SII_UT_ASSERT(check_parse(s7, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 340, sii_false));
        SII_UT_ASSERT(check_parse(s8, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 345, sii_false));
        SII_UT_ASSERT(check_parse(s9, FDateTime_TZ_AS_UTC,
            8813, 36235000 + 345, sii_false));
    }
    /* Week-day */
    {
        sii_char s0[] = "Sun 17 Feb 1994 10:03:55";
        sii_char s1[] = "Sunday 17 Feb 1994 10:03:55";
        sii_char s2[] = "Mon 17 Feb 1994 10:03:55";
        sii_char s3[] = "Monday 17 Feb 1994 10:03:55";
        sii_char s4[] = "Tue17 Feb 1994 10:03:55";
        sii_char s5[] = "Tuesday 17 Feb 1994 10:03:55";
        sii_char s6[] = "Wed 17 Feb 1994 10:03:55";
        sii_char s7[] = "Wednesday 17 Feb 1994 10:03:55";
        sii_char s8[] = "Thu 17 Feb 1994 10:03:55";
        sii_char s9[] = "Thursday 17 Feb 1994 10:03:55";
        sii_char s10[] = "Fri 17 Feb 1994 10:03:55";
        sii_char s11[] = "Friday 17 Feb 1994 10:03:55";
        sii_char s12[] = "Sat 17 Feb 1994 10:03:55";
        sii_char s13[] = "Saturday 17 Feb 1994 10:03:55";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s3, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s4, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s5, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s6, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s7, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s8, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s9, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s10, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s11, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s12, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
        SII_UT_ASSERT(check_parse(s13, FDateTime_TZ_AS_UTC,
            8813, 36235000, sii_false));
    }
    /* unknown token */
    {
        sii_char s0[] = "hoge 17 Feb 1994 10:03:55";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            0, 0, sii_true));
    }
    /* big year */
    {
        sii_char s0[] = "13 Sep 275760 00:00:01";
        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC,
            100000000, 1000, sii_false));
    }
    /* nonexistent date */
    {
        sii_char s0[] =   "70/70/70";
        sii_char s1[] =   "70/70/1970";
        sii_char s2[] =   "70/70/2004";

        SII_UT_ASSERT(check_parse(s0, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse(s1, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse(s2, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
}

static sii_bool
check_format(sii_char *in_s, sii_char *in_f, sii_char *in_t)
{
    FDateTime dt;
    sii_tm_struct tm;
    sii_wchar s[100], t[100];
    sii_int i;

    for (i = 0; in_s[i] != '\0'; i++) {
        s[i] = in_s[i];
    }
    SII_VERIFY(FDateTime_Parse(&dt, s, i, FDateTime_TZ_AS_UTC));
    FDateTime_UTCTmStruct(&dt, &tm);
    for (i = 0; in_f[i] != '\0'; i++) {
        s[i] = in_f[i];
    }
    s[i] = '\0';
    FDateTime_Format(t, SII_ARRAYSIZE(t), s, &tm);
    for (i = 0; in_t[i] != '\0'; i++) {
        if (t[i] != in_t[i]) {
            if (in_t[i] != '*') {
                return sii_false;
            }
        }
    }
    if (t[i] != '\0') {
        return sii_false;
    }
    return sii_true;
}

static void
test_04(void)
{
    sii_char *s = SII_T("Wed, 17 Feb 1994 10:03:55");
    sii_char *f[] = {
        SII_T("%A, %d-%b-%y %H:%M:%S"),    /* rfc850 old HTTP format */
        SII_T("%a, %d %b %Y %H:%M:%S"),    /* rfc1123 HTTP format */
        SII_T("%a %b %d %H:%M:%S %Y"),     /* ctime, asctime format */
        SII_T("%Y%m%dT%H%M%S"),            /* ISO8601 compact format */
        SII_T("%Y-%m-%dT%H:%M:%S"),        /* ISO8601 format compatible with W3C DTF and rfc3339 */
        SII_T("%a %b %#d %H:%M:%S %E"),    /* Date.toString() of IE JScript format. */
        SII_T("%a %b %d %H:%M:%S %Y")      /* Date.toString() of Mozilla JavaScript format. */
    };
    sii_char *t[] = {
        SII_T("Thursday, 17-Feb-94 10:03:55"),  /* rfc850 old HTTP format */
        SII_T("Thu, 17 Feb 1994 10:03:55"),     /* rfc1123 HTTP format */
        SII_T("Thu Feb 17 10:03:55 1994"),      /* ctime, asctime format */
        SII_T("19940217T100355"),               /* ISO8601 compact format */
        SII_T("1994-02-17T10:03:55"),           /* ISO8601 format compatible with W3C DTF and rfc3339 */
        SII_T("Thu Feb 17 10:03:55 1994"),      /* Date.toString() of IE JScript format. */
        SII_T("Thu Feb 17 10:03:55 1994")       /* Date.toString() of Mozilla JavaScript format. */
    };
    sii_int i;

    for (i = 0; i < SII_ARRAYSIZE(f); i++) {
        SII_UT_ASSERT(check_format(s, f[i], t[i]));
    }
}

static void
test_05(void)
{
    sii_char *s0 = SII_T("17 Feb 1994 10:03:55");
    sii_char *f0 = SII_T("%a, %d %b %Y %H:%M:%S");
    FDateTime dt;
    sii_tm_struct tm;
    sii_wchar s[100];
    sii_wchar f[100];
    sii_wchar t[100];
    sii_int i;

    for (i = 0; s0[i] != '\0'; i++) {
        s[i] = s0[i];
    }
    FDateTime_Parse(&dt, s, i, FDateTime_TZ_AS_UTC);
    FDateTime_UTCTmStruct(&dt, &tm);
    for (i = 0; f0[i] != '\0'; i++) {
        f[i] = f0[i];
    }
    f[i] = '\0';

    /* count char only */
    SII_UT_ASSERT(FDateTime_Format(sii_nil, 0, f, &tm) == 25);

    /* terminating null character */
    SII_UT_ASSERT(FDateTime_Format(t, 100, f, &tm) == 25 && t[25] == '\0');

    /* check overflow of out buffer */
    SII_UT_ASSERT(FDateTime_Format(t, 24, f, &tm) == 0);
}

static void
test_06(void)
{
    /* %a - abbreviated week-day name [Sun,Mon,...] */
    /* %A - full week-day name [Sunday,Monday,...] */
    /* %w - week-day as a decimal number, Sunday being 0 [0-6] */
    {
        sii_char *f0 = SII_T("%a");
        sii_char *f1 = SII_T("%A");
        sii_char *f2 = SII_T("%w");
        sii_char *s[] = {  SII_T("13 Feb 1994 10:03:55"),
                            SII_T("14 Feb 1994 10:03:55"),
                            SII_T("15 Feb 1994 10:03:55"),
                            SII_T("16 Feb 1994 10:03:55"),
                            SII_T("17 Feb 1994 10:03:55"),
                            SII_T("18 Feb 1994 10:03:55"),
                            SII_T("19 Feb 1994 10:03:55")};
        sii_char *t0[] = {SII_T("Sun"), SII_T("Mon"), SII_T("Tue"), SII_T("Wed"), SII_T("Thu"), SII_T("Fri"), SII_T("Sat")};
        sii_char *t1[] = {SII_T("Sunday"), SII_T("Monday"), SII_T("Tuesday"), SII_T("Wednesday"), SII_T("Thursday"), SII_T("Friday"), SII_T("Saturday")};
        sii_char *t2[] = {SII_T("0"), SII_T("1"), SII_T("2"), SII_T("3"), SII_T("4"), SII_T("5"), SII_T("6")};
        sii_int i;

        for (i = 0; i < SII_ARRAYSIZE(s); i++) {
            SII_UT_ASSERT(check_format(s[i], f0, t0[i]));
            SII_UT_ASSERT(check_format(s[i], f1, t1[i]));
            SII_UT_ASSERT(check_format(s[i], f2, t2[i]));
        }
    }
    /* %b - abbreviated month name [Jan,Feb,...] */
    /* %B - full month name [January,February,...] */
    /* %m - month as a decimal number [1-12] */
    {
        sii_char *f0 = SII_T("%b");
        sii_char *f1 = SII_T("%B");
        sii_char *f2 = SII_T("%m");
        sii_char *f3 = SII_T("%#m");
        sii_char *s[] = { SII_T("17 Jan 1994 10:03:55"),
                           SII_T("17 Feb 1994 10:03:55"),
                           SII_T("17 Mar 1994 10:03:55"),
                           SII_T("17 Apr 1994 10:03:55"),
                           SII_T("17 May 1994 10:03:55"),
                           SII_T("17 Jun 1994 10:03:55"),
                           SII_T("17 Jul 1994 10:03:55"),
                           SII_T("17 Aug 1994 10:03:55"),
                           SII_T("17 Sep 1994 10:03:55"),
                           SII_T("17 Oct 1994 10:03:55"),
                           SII_T("17 Nov 1994 10:03:55"),
                           SII_T("17 Dec 1994 10:03:55")};
        sii_char *t0[] = { SII_T("Jan"), SII_T("Feb"), SII_T("Mar"), SII_T("Apr"), SII_T("May"), SII_T("Jun"),
                            SII_T("Jul"), SII_T("Aug"), SII_T("Sep"), SII_T("Oct"), SII_T("Nov"), SII_T("Dec")};
        sii_char *t1[] = { SII_T("January"), SII_T("February"), SII_T("March"), SII_T("April"), SII_T("May"), SII_T("June"),
                            SII_T("July"), SII_T("August"), SII_T("September"), SII_T("October"), SII_T("November"), SII_T("December")};
        sii_char *t2[] = { SII_T("01"), SII_T("02"), SII_T("03"), SII_T("04"), SII_T("05"), SII_T("06"), SII_T("07"), SII_T("08"), SII_T("09"), SII_T("10"), SII_T("11"), SII_T("12")};
        sii_char *t3[] = { SII_T("1"), SII_T("2"), SII_T("3"), SII_T("4"), SII_T("5"), SII_T("6"), SII_T("7"), SII_T("8"), SII_T("9"), SII_T("10"), SII_T("11"), SII_T("12")};
        sii_int i;

        for (i = 0; i < SII_ARRAYSIZE(s); i++) {
            SII_UT_ASSERT(check_format(s[i], f0, t0[i]));
            SII_UT_ASSERT(check_format(s[i], f1, t1[i]));
            SII_UT_ASSERT(check_format(s[i], f2, t2[i]));
            SII_UT_ASSERT(check_format(s[i], f3, t3[i]));
        }
    }
    /* %d - month-day as a decimal number [1-28,29,30,31] */
    {
        sii_char *f0 = SII_T("%d");
        sii_char *f1 = SII_T("%#d");
        sii_char *s0 = SII_T("7 Feb 1994 10:03:55");
        sii_char *t0 = SII_T("07");
        sii_char *t1 = SII_T("7");

        SII_UT_ASSERT(check_format(s0, f0, t0));
        SII_UT_ASSERT(check_format(s0, f1, t1));
    }
    /* %E - year as a decimal number with a century, and added B.C. if necessary */
    /* %y - year as a decimal number without a century [00-99] */
    /* %Y - year as a decimal number with a century */
    {
        sii_char *f0 = SII_T("%E");
        sii_char *f1 = SII_T("%y");
        sii_char *f2 = SII_T("%#y");
        sii_char *f3 = SII_T("%Y");
        sii_char *s0 = SII_T("7 Feb 2 10:03:55");
        sii_char *s1 = SII_T("7 Feb 2 B.C. 10:03:55");
        sii_char *t0 = SII_T("2");
        sii_char *t1 = SII_T("2 B.C.");
        sii_char *t2 = SII_T("02");
        sii_char *t3 = SII_T("-01");
        sii_char *t4 = SII_T("2");
        sii_char *t5 = SII_T("-1");
        sii_char *t6 = SII_T("2");
        sii_char *t7 = SII_T("-1");

        SII_UT_ASSERT(check_format(s0, f0, t0));
        SII_UT_ASSERT(check_format(s1, f0, t1));
        SII_UT_ASSERT(check_format(s0, f1, t2));
        SII_UT_ASSERT(check_format(s1, f1, t3));
        SII_UT_ASSERT(check_format(s0, f2, t4));
        SII_UT_ASSERT(check_format(s1, f2, t5));
        SII_UT_ASSERT(check_format(s0, f3, t6));
        SII_UT_ASSERT(check_format(s1, f3, t7));
    }
    /* %F - millisecond as a decimal number [0-999] */
    {
        sii_char *f0 = SII_T("%F");
        sii_char *f1 = SII_T("%#F");
        sii_char *s0 = SII_T("7 Feb 1994 10:03:55.012");
        sii_char *t0 = SII_T("012");
        sii_char *t1 = SII_T("12");

        SII_UT_ASSERT(check_format(s0, f0, t0));
        SII_UT_ASSERT(check_format(s0, f1, t1));
    }
    /* %H - hour as a decimal number using a 24-hour clock [0-23] */
    /* %I - hour as a decimal number using a 12-hour clock [1-12] */
    /* %p - either AM or PM according to the given time value. */
    {
        sii_char *f0 = SII_T("%H");
        sii_char *f1 = SII_T("%#H");
        sii_char *f2 = SII_T("%I %p");
        sii_char *f3 = SII_T("%#I %p");
        sii_char *s0 = SII_T("7 Feb 1994 09:03:55");
        sii_char *s1 = SII_T("7 Feb 1994 19:03:55");
        sii_char *t0 = SII_T("09");
        sii_char *t1 = SII_T("19");
        sii_char *t2 = SII_T("9");
        sii_char *t3 = SII_T("19");
        sii_char *t4 = SII_T("09 AM");
        sii_char *t5 = SII_T("07 PM");
        sii_char *t6 = SII_T("9 AM");
        sii_char *t7 = SII_T("7 PM");

        SII_UT_ASSERT(check_format(s0, f0, t0));
        SII_UT_ASSERT(check_format(s1, f0, t1));
        SII_UT_ASSERT(check_format(s0, f1, t2));
        SII_UT_ASSERT(check_format(s1, f1, t3));
        SII_UT_ASSERT(check_format(s0, f2, t4));
        SII_UT_ASSERT(check_format(s1, f2, t5));
        SII_UT_ASSERT(check_format(s0, f3, t6));
        SII_UT_ASSERT(check_format(s1, f3, t7));
    }
    /* %j - year-day as a decimal number [0-364,365] */
    {
        sii_char *f0 = SII_T("%j");
        sii_char *f1 = SII_T("%#j");
        sii_char *s0 = SII_T("7 Feb 1994 10:03:55");
        sii_char *t0 = SII_T("037");
        sii_char *t1 = SII_T("37");

        SII_UT_ASSERT(check_format(s0, f0, t0));
        SII_UT_ASSERT(check_format(s0, f1, t1));
    }
    /* %M - minute as a decimal number [0-59] */
    {
        sii_char *f0 = SII_T("%M");
        sii_char *f1 = SII_T("%#M");
        sii_char *s0 = SII_T("7 Feb 1994 10:03:55");
        sii_char *t0 = SII_T("03");
        sii_char *t1 = SII_T("3");

        SII_UT_ASSERT(check_format(s0, f0, t0));
        SII_UT_ASSERT(check_format(s0, f1, t1));
    }
    /* %S - second as a decimal number [0-59] */
    {
        sii_char *f0 = SII_T("%S");
        sii_char *f1 = SII_T("%#S");
        sii_char *s0 = SII_T("7 Feb 1994 10:03:05");
        sii_char *t0 = SII_T("05");
        sii_char *t1 = SII_T("5");

        SII_UT_ASSERT(check_format(s0, f0, t0));
        SII_UT_ASSERT(check_format(s0, f1, t1));
    }
    /* %z - time-zone offset as sign and "hh:mm" format */
    /* %Z - time-zone offset as a decimal number */
    {
        sii_char *f0 = SII_T("%z");
        sii_char *f1 = SII_T("%Z");
        sii_char *f2 = SII_T("%#z");
        sii_char *f3 = SII_T("%#Z");
        sii_char *s0 = SII_T("7 Feb 1994 10:03:05");
        sii_int i = FDateTime_TZOffset();

        if (i == 0) {
            sii_char *t0 = SII_T("");
            sii_char *t1 = SII_T("Z");

            SII_UT_ASSERT(check_format(s0, f0, t0));
            SII_UT_ASSERT(check_format(s0, f1, t0));
            SII_UT_ASSERT(check_format(s0, f2, t1));
            SII_UT_ASSERT(check_format(s0, f3, t1));
        } else if (i > 0) {
            sii_char *t0 = SII_T("-**:**");
            sii_char *t1 = SII_T("-****");

            SII_UT_ASSERT(check_format(s0, f0, t0));
            SII_UT_ASSERT(check_format(s0, f1, t1));
            SII_UT_ASSERT(check_format(s0, f2, t0));
            SII_UT_ASSERT(check_format(s0, f3, t1));
        } else {
            sii_char *t0 = SII_T("+**:**");
            sii_char *t1 = SII_T("+****");

            SII_UT_ASSERT(check_format(s0, f0, t0));
            SII_UT_ASSERT(check_format(s0, f1, t1));
            SII_UT_ASSERT(check_format(s0, f2, t0));
            SII_UT_ASSERT(check_format(s0, f3, t1));
        }
    }
    /* %% - a literal '%' character */
    {
        sii_char *f0 = SII_T("%%");
        sii_char *s0 = SII_T("7 Feb 1994 10:03:05");
        sii_char *t0 = SII_T("%");

        SII_UT_ASSERT(check_format(s0, f0, t0));
    }
}

static sii_bool
check_parse_w3cdtf(sii_char *in_s, sii_int in_flag, sii_int in_day, sii_int in_msec, sii_bool in_error)
{
    FDateTime dt;
    sii_wchar s[100];
    sii_int i;
    sii_bool b;

    for (i = 0; in_s[i] != '\0'; i++) {
        s[i] = in_s[i];
    }
    b = FDateTime_ParseW3CDTF(&dt, s, i, in_flag);
    if (in_error) {
        return (sii_bool)!b;
    } else {
        return (sii_bool)(dt.fDay == in_day && dt.fMsec == in_msec);
    }
}

static void
test_07(void)
{
    {
        sii_char *s[] = {
            SII_T("1994"),
            SII_T("1994-01"),
            SII_T("1994-01-01"),
            SII_T("1994-01-01T00:00Z"),
            SII_T("1994-01-01T00:00:00Z"),
            SII_T("1994-01-01T00:00:00.0Z"),
            SII_T("1994-01-01T00:00+00:00"),
            SII_T("1994-01-01T00:00:00+00:00"),
            SII_T("1994-01-01T00:00:00.0+00:00"),
            SII_T("1994-01-01T00:00-00:00"),
            SII_T("1994-01-01T00:00:00-00:00"),
            SII_T("1994-01-01T00:00:00.0-00:00")
        };
        sii_int i;
        for (i = 0; i < SII_ARRAYSIZE(s); i++) {
            SII_UT_ASSERT(check_parse_w3cdtf(s[i], FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        }
    }
    /* YYYY */
    {
        sii_char *s0 = SII_T("1994");
        sii_char *s1 = SII_T("199");
        sii_char *s2 = SII_T("19944");
        sii_char *s3 = SII_T("1994-");
        sii_char *s4 = SII_T("1994Z");

        SII_UT_ASSERT(check_parse_w3cdtf(s0, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s1, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s2, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s3, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s4, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
    /* YYYY-MM */
    {
        sii_char *s0 = SII_T("1994-01");
        sii_char *s1 = SII_T("1994-12");
        sii_char *s2 = SII_T("1994-1");
        sii_char *s3 = SII_T("1994-001");
        sii_char *s4 = SII_T("1994-01-");
        sii_char *s5 = SII_T("1994-01Z");
        sii_char *s6 = SII_T("1994-00");
        sii_char *s7 = SII_T("1994-13");

        SII_UT_ASSERT(check_parse_w3cdtf(s0, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s1, FDateTime_TZ_AS_UTC, 9100, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s2, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s3, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s4, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s5, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s6, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s7, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
    /* YYYY-MM-DD */
    {
        sii_char *s0 = SII_T("1994-01-01");
        sii_char *s1 = SII_T("1994-12-31");
        sii_char *s2 = SII_T("1994-01-1");
        sii_char *s3 = SII_T("1994-01-001");
        sii_char *s4 = SII_T("1994-01-01Z");
        sii_char *s5 = SII_T("1994-01-01T");
        sii_char *s6 = SII_T("1994-01-00");
        sii_char *s7 = SII_T("1994-01-32");

        SII_UT_ASSERT(check_parse_w3cdtf(s0, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s1, FDateTime_TZ_AS_UTC, 9130, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s2, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s3, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s4, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s5, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s6, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s7, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
    /* YYYY-MM-DDThh:mm */
    {
        sii_char *s0 = SII_T("1994-01-01T00:00Z");
        sii_char *s1 = SII_T("1994-12-31T23:59Z");
        sii_char *s2 = SII_T("1994-01-01T00:00+00:00");
        sii_char *s3 = SII_T("1994-12-31T00:00+23:59");
        sii_char *s4 = SII_T("1994-01-01T00:00-00:00");
        sii_char *s5 = SII_T("1994-12-31T00:00-23:59");

        sii_char *s6 = SII_T("1994-01-01T0Z");
        sii_char *s7 = SII_T("1994-01-01T00Z");
        sii_char *s8 = SII_T("1994-01-01T00:Z");
        sii_char *s9 = SII_T("1994-01-01T00:0Z");
        sii_char *s10 = SII_T("1994-01-01T24:00Z");
        sii_char *s11 = SII_T("1994-01-01T00:60Z");
        sii_char *s12 = SII_T("1994-01-01T00:00X");

        SII_UT_ASSERT(check_parse_w3cdtf(s0, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s1, FDateTime_TZ_AS_UTC, 9130, 86340000, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s2, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s3, FDateTime_TZ_AS_UTC, 9129, 60000, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s4, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s5, FDateTime_TZ_AS_UTC, 9130, 86340000, sii_false));

        SII_UT_ASSERT(check_parse_w3cdtf(s6, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s7, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s8, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s9, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s10, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s11, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s12, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
    /* YYYY-MM-DDThh:mm:ss */
    {
        sii_char *s0 = SII_T("1994-01-01T00:00:00Z");
        sii_char *s1 = SII_T("1994-12-31T23:59:59Z");
        sii_char *s2 = SII_T("1994-01-01T00:00:00+00:00");
        sii_char *s3 = SII_T("1994-12-31T00:00:00+23:59");
        sii_char *s4 = SII_T("1994-01-01T00:00:00-00:00");
        sii_char *s5 = SII_T("1994-12-31T00:00:00-23:59");

        sii_char *s6 = SII_T("1994-01-01T00:00:Z");
        sii_char *s7 = SII_T("1994-01-01T00:00:0Z");
        sii_char *s8 = SII_T("1994-01-01T00:00:60Z");
        sii_char *s9 = SII_T("1994-01-01T00:00:00X");

        SII_UT_ASSERT(check_parse_w3cdtf(s0, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s1, FDateTime_TZ_AS_UTC, 9130, 86399000, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s2, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s3, FDateTime_TZ_AS_UTC, 9129, 60000, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s4, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s5, FDateTime_TZ_AS_UTC, 9130, 86340000, sii_false));

        SII_UT_ASSERT(check_parse_w3cdtf(s6, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s7, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s8, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s9, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
    /* YYYY-MM-DDThh:mm:ss.sss */
    {
        sii_char *s0 = SII_T("1994-01-01T00:00:00.000Z");
        sii_char *s1 = SII_T("1994-12-31T23:59:59.999Z");
        sii_char *s2 = SII_T("1994-01-01T00:00:00.0+00:00");
        sii_char *s3 = SII_T("1994-12-31T00:00:00.6+23:59");
        sii_char *s4 = SII_T("1994-01-01T00:00:00.66-00:00");
        sii_char *s5 = SII_T("1994-12-31T00:00:00.666-23:59");
        sii_char *s6 = SII_T("1994-12-31T00:00:00.6666-23:59");

        sii_char *s7 = SII_T("1994-01-01T00:00:00.Z");
        sii_char *s8 = SII_T("1994-01-01T00:00:00.0X");

        SII_UT_ASSERT(check_parse_w3cdtf(s0, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s1, FDateTime_TZ_AS_UTC, 9130, 86399999, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s2, FDateTime_TZ_AS_UTC, 8766, 0, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s3, FDateTime_TZ_AS_UTC, 9129, 60600, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s4, FDateTime_TZ_AS_UTC, 8766, 660, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s5, FDateTime_TZ_AS_UTC, 9130, 86340666, sii_false));
        SII_UT_ASSERT(check_parse_w3cdtf(s6, FDateTime_TZ_AS_UTC, 9130, 86340666, sii_false));

        SII_UT_ASSERT(check_parse_w3cdtf(s7, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s8, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
    /* TZD */
    {
        sii_char *s0 = SII_T("1994-01-01T00:00");
        sii_char *s1 = SII_T("1994-01-01T00:00:00");
        sii_char *s2 = SII_T("1994-01-01T00:00:00.0");
        sii_char *s3 = SII_T("1994-01-01T00:00:00.0+0");
        sii_char *s4 = SII_T("1994-01-01T00:00:00.0+00");
        sii_char *s5 = SII_T("1994-01-01T00:00:00.0+00:");
        sii_char *s6 = SII_T("1994-01-01T00:00:00.0+00:0");
        sii_char *s7 = SII_T("1994-01-01T00:00:00.0+24:00");
        sii_char *s8 = SII_T("1994-01-01T00:00:00.0+00:60");

        SII_UT_ASSERT(check_parse_w3cdtf(s0, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s1, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s2, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s3, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s4, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s5, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s6, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s7, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
        SII_UT_ASSERT(check_parse_w3cdtf(s8, FDateTime_TZ_AS_UTC, 0, 0, sii_true));
    }
    /* FDateTime_TZ_AS_UTC flag */
    {
        sii_char *s0 = SII_T("1994");
        sii_char *s1 = SII_T("1994-01");
        sii_char *s2 = SII_T("1994-01-01");
        sii_char *s3 = SII_T("1994-01-01T00:00Z");
        sii_int i = FDateTime_TZOffset() * 60 * 1000;

        if (i <= 0) {
            SII_UT_ASSERT(check_parse_w3cdtf(s0, 0, 8765, 24 * 60 * 60 * 1000 + i, sii_false));
            SII_UT_ASSERT(check_parse_w3cdtf(s1, 0, 8765, 24 * 60 * 60 * 1000 + i, sii_false));
            SII_UT_ASSERT(check_parse_w3cdtf(s2, 0, 8765, 24 * 60 * 60 * 1000 + i, sii_false));
        } else {
            SII_UT_ASSERT(check_parse_w3cdtf(s0, 0, 8766, i, sii_false));
            SII_UT_ASSERT(check_parse_w3cdtf(s1, 0, 8766, i, sii_false));
            SII_UT_ASSERT(check_parse_w3cdtf(s2, 0, 8766, i, sii_false));
        }
        SII_UT_ASSERT(check_parse_w3cdtf(s3, 0, 8766, 0, sii_false));
    }
}

#if 0
static void
test_99(void)
{
    FDateTime datetime;
    sii_wchar s0[] = {'1','3',' ','S','e','p',' ','2','7','5','7','6','0',' ','0','0',':','0','0',':','0','0',' ','G','M','T'};
    FDateTime_Parse(&datetime, s0, SII_ARRAYSIZE(s0), FDateTime_YEAR_CORRECT_STATIC);
    SII_DP(("%d %d", datetime.fDay, datetime.fMsec));
}
#endif

SII_UT_TESTCASE(sii_nil) void
test_0001(utFTestFixture *in_fixture)
{
    test_00();

    test_01();
    test_02();
    test_03();
    test_04();
    test_05();
    test_06();
    test_07();

    /*test_99();*/
}
