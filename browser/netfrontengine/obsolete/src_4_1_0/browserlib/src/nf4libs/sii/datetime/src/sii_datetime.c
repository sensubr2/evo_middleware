/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/datetime.h>
#include <sii/peer_system.h>
#include <sii/unicode.h>

#define FDateTime_DAYS_4YEARS       (365 * 3 + 366)
#define FDateTime_DAYS_4YEARS_X     (365 * 4)
#define FDateTime_DAYS_100YEARS     (FDateTime_DAYS_4YEARS * 24 + FDateTime_DAYS_4YEARS_X)
#define FDateTime_DAYS_100YEARS_X   (FDateTime_DAYS_4YEARS * 25)
#define FDateTime_DAYS_400YEARS     (FDateTime_DAYS_100YEARS * 3 + FDateTime_DAYS_100YEARS_X)
#define FDateTime_DAYS_1971_2000    (365 + FDateTime_DAYS_4YEARS * 7 + 365)

struct FDateTime_TokenInfo_ {
    SII_ROM sii_wchar *fPtr;
    sii_int fType;
    sii_int fValue;
};
typedef struct FDateTime_TokenInfo_ FDateTime_TokenInfo;

/* constants for FDateTime_TokenInfo.fType */
enum {
    FDateTime_TOKEN_TYPE_MONTH,
    FDateTime_TOKEN_TYPE_TZAREA,
    FDateTime_TOKEN_TYPE_AMPM,
    FDateTime_TOKEN_TYPE_BCAD,
    FDateTime_TOKEN_TYPE_WEEKDAY,
    FDateTime_TOKEN_TYPEs
};

#define FDateTime_TOKEN_INFO_WEEKDAY_START_INDEX 0
#define FDateTime_TOKEN_INFO_TIMEZONE_START_INDEX 7
#define FDateTime_TOKEN_INFO_BCAD_START_INDEX 19
#define FDateTime_TOKEN_INFO_AMPM_START_INDEX 23
#define FDateTime_TOKEN_INFO_MONTH_START_INDEX 27

#define FDateTime_GET_TOKEN_NAME_WEEKDAY(n) (sii_wchar *)(cFDateTime_TokenInfo[FDateTime_TOKEN_INFO_WEEKDAY_START_INDEX + (n)].fPtr)
#define FDateTime_GET_TOKEN_NAME_MONTH(n) (sii_wchar *)(cFDateTime_TokenInfo[FDateTime_TOKEN_INFO_MONTH_START_INDEX + (n)].fPtr)
#define FDateTime_GET_TOKEN_NAME_BCAD(n) (sii_wchar *)(cFDateTime_TokenInfo[FDateTime_TOKEN_INFO_BCAD_START_INDEX + (n)].fPtr)
#define FDateTime_GET_TOKEN_NAME_AMPM(n) (sii_wchar *)(cFDateTime_TokenInfo[FDateTime_TOKEN_INFO_AMPM_START_INDEX + (n)].fPtr)

/* variable */

SII_PRIVATE SII_ROM sii_int cFDateTime_BeginDaysOfMonth[2][12] = {
    {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
    {0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335}
};

SII_PRIVATE SII_ROM sii_int cFDateTime_MaxDaysOfMonth[2][12] = {
    {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
    {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}
};

SII_PRIVATE SII_ROM sii_wchar cFDateTime_TokenName[222] = {
      'S',  'u',  'n',  'd',  'a',  'y', '\0',  'M',  'o',  'n',  'd',  'a',  'y', '\0',  'T',  'u',
      'e',  's',  'd',  'a',  'y', '\0',  'W',  'e',  'd',  'n',  'e',  's',  'd',  'a',  'y', '\0',
      'T',  'h',  'u',  'r',  's',  'd',  'a',  'y', '\0',  'F',  'r',  'i',  'd',  'a',  'y', '\0',
      'S',  'a',  't',  'u',  'r',  'd',  'a',  'y', '\0',  'G',  'M',  'T', '\0',  'U',  'T', '\0',
      'U',  'T',  'C', '\0',  'E',  'S',  'T', '\0',  'E',  'D',  'T', '\0',  'C',  'S',  'T', '\0',
      'C',  'D',  'T', '\0',  'M',  'S',  'T', '\0',  'M',  'D',  'T', '\0',  'P',  'S',  'T', '\0',
      'P',  'D',  'T', '\0',  'J',  'S',  'T', '\0',  'B',  '.',  'C',  '.', '\0',  'A',  '.',  'D',
      '.', '\0',  'B',  'C', '\0',  'A',  'D', '\0',  'A',  'M', '\0',  'P',  'M', '\0',  'A',  '.',
      'M',  '.', '\0',  'P',  '.',  'M',  '.', '\0',  'J',  'a',  'n',  'u',  'a',  'r',  'y', '\0',
      'F',  'e',  'b',  'r',  'u',  'a',  'r',  'y', '\0',  'M',  'a',  'r',  'c',  'h', '\0',  'A',
      'p',  'r',  'i',  'l', '\0',  'M',  'a',  'y', '\0',  'J',  'u',  'n',  'e', '\0',  'J',  'u',
      'l',  'y', '\0',  'A',  'u',  'g',  'u',  's',  't', '\0',  'S',  'e',  'p',  't',  'e',  'm',
      'b',  'e',  'r', '\0',  'O',  'c',  't',  'o',  'b',  'e',  'r', '\0',  'N',  'o',  'v',  'e',
      'm',  'b',  'e',  'r', '\0',  'D',  'e',  'c',  'e',  'm',  'b',  'e',  'r', '\0'
};
SII_PRIVATE SII_ROM FDateTime_TokenInfo cFDateTime_TokenInfo[39] = {
    {cFDateTime_TokenName +   0, FDateTime_TOKEN_TYPE_WEEKDAY, 0}, /* Sunday */
    {cFDateTime_TokenName +   7, FDateTime_TOKEN_TYPE_WEEKDAY, 1}, /* Monday */
    {cFDateTime_TokenName +  14, FDateTime_TOKEN_TYPE_WEEKDAY, 2}, /* Tuesday */
    {cFDateTime_TokenName +  22, FDateTime_TOKEN_TYPE_WEEKDAY, 3}, /* Wednesday */
    {cFDateTime_TokenName +  32, FDateTime_TOKEN_TYPE_WEEKDAY, 4}, /* Thursday */
    {cFDateTime_TokenName +  41, FDateTime_TOKEN_TYPE_WEEKDAY, 5}, /* Friday */
    {cFDateTime_TokenName +  48, FDateTime_TOKEN_TYPE_WEEKDAY, 6}, /* Saturday */
    {cFDateTime_TokenName +  57, FDateTime_TOKEN_TYPE_TZAREA,  0 * FDateTime_MINS_PER_HOUR}, /* GMT (Greenwich Mean Time) */
    {cFDateTime_TokenName +  61, FDateTime_TOKEN_TYPE_TZAREA,  0 * FDateTime_MINS_PER_HOUR}, /* UT (Universal Time) */
    {cFDateTime_TokenName +  64, FDateTime_TOKEN_TYPE_TZAREA,  0 * FDateTime_MINS_PER_HOUR}, /* UTC (Universal Coordinate Time) */
    {cFDateTime_TokenName +  68, FDateTime_TOKEN_TYPE_TZAREA,  5 * FDateTime_MINS_PER_HOUR}, /* EST (US Eastern Standard Time) */
    {cFDateTime_TokenName +  72, FDateTime_TOKEN_TYPE_TZAREA,  4 * FDateTime_MINS_PER_HOUR}, /* EDT (US Eastern Daylight Saving Time) */
    {cFDateTime_TokenName +  76, FDateTime_TOKEN_TYPE_TZAREA,  6 * FDateTime_MINS_PER_HOUR}, /* CST (US Central Standard Time) */
    {cFDateTime_TokenName +  80, FDateTime_TOKEN_TYPE_TZAREA,  5 * FDateTime_MINS_PER_HOUR}, /* CDT (US Central Daylight Saving Time) */
    {cFDateTime_TokenName +  84, FDateTime_TOKEN_TYPE_TZAREA,  7 * FDateTime_MINS_PER_HOUR}, /* MST (US Mountain Standard Time) */
    {cFDateTime_TokenName +  88, FDateTime_TOKEN_TYPE_TZAREA,  6 * FDateTime_MINS_PER_HOUR}, /* MDT (US Mountain Daylight Saving Time) */
    {cFDateTime_TokenName +  92, FDateTime_TOKEN_TYPE_TZAREA,  8 * FDateTime_MINS_PER_HOUR}, /* PST (US Pacific Standard Time) */
    {cFDateTime_TokenName +  96, FDateTime_TOKEN_TYPE_TZAREA,  7 * FDateTime_MINS_PER_HOUR}, /* PDT (US Pacific Daylight Saving Time) */
    {cFDateTime_TokenName + 100, FDateTime_TOKEN_TYPE_TZAREA, -9 * FDateTime_MINS_PER_HOUR}, /* JST (Japan Standard Time) */
    {cFDateTime_TokenName + 104, FDateTime_TOKEN_TYPE_BCAD, 0}, /* B.C. */
    {cFDateTime_TokenName + 109, FDateTime_TOKEN_TYPE_BCAD, 1}, /* A.D. */
    {cFDateTime_TokenName + 114, FDateTime_TOKEN_TYPE_BCAD, 0}, /* BC */
    {cFDateTime_TokenName + 117, FDateTime_TOKEN_TYPE_BCAD, 1}, /* AD */
    {cFDateTime_TokenName + 120, FDateTime_TOKEN_TYPE_AMPM, 0}, /* AM */
    {cFDateTime_TokenName + 123, FDateTime_TOKEN_TYPE_AMPM, 1}, /* PM */
    {cFDateTime_TokenName + 126, FDateTime_TOKEN_TYPE_AMPM, 0}, /* A.M. */
    {cFDateTime_TokenName + 131, FDateTime_TOKEN_TYPE_AMPM, 1}, /* P.M. */
    {cFDateTime_TokenName + 136, FDateTime_TOKEN_TYPE_MONTH,  0}, /* January */
    {cFDateTime_TokenName + 144, FDateTime_TOKEN_TYPE_MONTH,  1}, /* February */
    {cFDateTime_TokenName + 153, FDateTime_TOKEN_TYPE_MONTH,  2}, /* March */
    {cFDateTime_TokenName + 159, FDateTime_TOKEN_TYPE_MONTH,  3}, /* April */
    {cFDateTime_TokenName + 165, FDateTime_TOKEN_TYPE_MONTH,  4}, /* May */
    {cFDateTime_TokenName + 169, FDateTime_TOKEN_TYPE_MONTH,  5}, /* June */
    {cFDateTime_TokenName + 174, FDateTime_TOKEN_TYPE_MONTH,  6}, /* July */
    {cFDateTime_TokenName + 179, FDateTime_TOKEN_TYPE_MONTH,  7}, /* August */
    {cFDateTime_TokenName + 186, FDateTime_TOKEN_TYPE_MONTH,  8}, /* September */
    {cFDateTime_TokenName + 196, FDateTime_TOKEN_TYPE_MONTH,  9}, /* October */
    {cFDateTime_TokenName + 204, FDateTime_TOKEN_TYPE_MONTH, 10}, /* November */
    {cFDateTime_TokenName + 213, FDateTime_TOKEN_TYPE_MONTH, 11}  /* December */
};

/* fucntion */

static sii_int
FDateTime_DaysFromYear(sii_int in_year)
{
    sii_int n;

    in_year -= 2000;
    n = 365 * in_year;
    if (in_year >= 1) {
        in_year--;
        n += in_year / 4 - in_year / 100 + in_year / 400 + 1;
    } else {
        in_year = -in_year;
        n -= in_year / 4 - in_year / 100 + in_year / 400;
    }
    return n + FDateTime_DAYS_1971_2000;
}

static sii_int
FDateTime_4YearsFromDays(sii_int in_days)
{
    in_days -= 366;
    if (in_days < 0) {
        return 0;
    } else {
        return in_days / 365 + 1;
    }
}

static sii_int
FDateTime_400YearsFromDays(sii_int in_days)
{
    sii_int a, b, c, d;

    a = in_days - FDateTime_DAYS_100YEARS_X;
    if (a < 0) {
        return in_days / FDateTime_DAYS_4YEARS * 4 + FDateTime_4YearsFromDays(in_days % FDateTime_DAYS_4YEARS);
    } else {
        b = a % FDateTime_DAYS_100YEARS;
        c = b - FDateTime_DAYS_4YEARS_X;
        if (c < 0) {
            d = b / 365;
        } else {
            d = (c / FDateTime_DAYS_4YEARS + 1) * 4 + FDateTime_4YearsFromDays(c % FDateTime_DAYS_4YEARS);
        }
        return (a / FDateTime_DAYS_100YEARS + 1) * 100 + d;
    }
}

static sii_int
FDateTime_YearFromDays(sii_int in_days)
{
    sii_int n;

    in_days -= FDateTime_DAYS_1971_2000;
    if (in_days >= 0) {
        return 2000 + in_days / FDateTime_DAYS_400YEARS * 400 + FDateTime_400YearsFromDays(in_days % FDateTime_DAYS_400YEARS);
    } else {
        n = (-1 - in_days) / FDateTime_DAYS_400YEARS + 1;
        return 2000 - n * 400 + FDateTime_400YearsFromDays(in_days + n * FDateTime_DAYS_400YEARS);
    }
}

static sii_int
FDateTime_InLeapYear(sii_int in_year)
{
    /*  Only the existence of the rest is judged. So it doesn't need to mind the sign of in_year. */
    return (in_year % 4 != 0) || ((in_year % 100 == 0) && (in_year % 400 != 0)) ? 0 : 1;
}

static void
FDateTime_AdjustDateTime(FDateTime *self)
{
    sii_int n, msecs;

    msecs = self->fMsec;

    if (msecs >= FDateTime_MSECS_PER_DAY) {
        n = msecs / FDateTime_MSECS_PER_DAY;
    } else if (msecs < 0) {
        n = -((-1 - msecs) / FDateTime_MSECS_PER_DAY + 1);
    } else {
        return;
    }
    self->fDay += n;
    self->fMsec -= n * FDateTime_MSECS_PER_DAY;
}

static void
FDateTime_OutputChar(sii_int in_c, sii_int *inout_rest, sii_wchar **out_s)
{
    /* When the out_s is sii_nil, it does not actually output anything. */

    if (*out_s && *inout_rest > 0) {
        *(*out_s)++ = (sii_wchar)in_c;
    }
    (*inout_rest)--;
}

static void
FDateTime_OutputStr(sii_wchar *in_s, sii_int in_maxsize, sii_int *inout_rest, sii_wchar **out_s)
{
    /* Caution : Don't write in the out_s directly. Use FDateTime_OutputChar(). */

    while (*in_s != '\0' && in_maxsize-- > 0) {
        FDateTime_OutputChar(*in_s++, inout_rest, out_s);
    }
}

static void
FDateTime_OutputNum(sii_int in_n, sii_int in_digit, sii_bool in_zerosuppress,
        sii_int *inout_rest, sii_wchar **out_s)
{
    /* Caution : Don't write in the out_s directly. Use FDateTime_OutputChar(). */

    sii_wchar buf[10]; /* the longest is "2147483647" */
    sii_wchar *p;
    sii_int n, digit;

    /* When the in_digit is negative, it means that there is no limitation. */

    if (in_n < 0) {
        in_n = -in_n;
        FDateTime_OutputChar('-', inout_rest, out_s);
    }
    p = &buf[10];
    do {
        n = in_n / 10;
        *--p = (sii_wchar)(in_n - n * 10 + SII_C('0'));
        in_n = n;
    } while (in_n != 0);
    digit = &buf[10] - p;
    if (in_digit >= 0 && in_digit < digit) {
        p += digit - in_digit;
        digit = in_digit;
    } else if (!in_zerosuppress && in_digit > digit) {
        while (in_digit > digit) {
            FDateTime_OutputChar('0', inout_rest, out_s);
            in_digit--;
        }
    }
    while (digit > 0) {
        FDateTime_OutputChar(*p++, inout_rest, out_s);
        digit--;
    }
}

/* API */

/*
    The specification of FDateTime_TZOffset().

    * The return value is the difference in time based on UTC. A unit is minute.
      e.g. -(9 * 60) in Japan.
*/
sii_int
FDateTime_TZOffset(void)
{
    return sii_peer_datetime_get_tzoffset();
}

/*
    The specification of FDateTime_CurrentDateTime().

    * The self is based on UTC.

*/
sii_bool
FDateTime_CurrentDateTime(FDateTime *self)
{
    sii_tm_struct tm;

    if (sii_peer_datetime_get_current_datetime(&tm.fYear, &tm.fMon, &tm.fMday,
            &tm.fHour, &tm.fMin, &tm.fSec, &tm.fMsec) != SII_E_OK) {
        self->fDay = self->fMsec = 0;
        return sii_false;
    } else {
        FDateTime_RegionDateTime(self, &tm);
        return sii_true;
    }
}

/*
    The specification of FDateTime_UTCTmStruct().

    * The self is based on UTC. The out_tm is based on UTC, too.
*/
void
FDateTime_UTCTmStruct(FDateTime *self, sii_tm_struct *out_tm)
{
    sii_int year, mon, ydays, wday, leap, msecs;

    year = FDateTime_YearFromDays(self->fDay);
    out_tm->fYear = year;

    ydays = self->fDay - FDateTime_DaysFromYear(year);
    out_tm->fYday = ydays;

    leap = FDateTime_InLeapYear(year);

    mon = ydays / 31;
    if (ydays >= cFDateTime_BeginDaysOfMonth[leap][mon + 1] && mon != 11) {
        mon++;
    }
    out_tm->fMon = mon;

    out_tm->fMday = ydays - cFDateTime_BeginDaysOfMonth[leap][mon] + 1;

    wday = (self->fDay + 4) % 7;
    if (wday < 0) {
        wday += 7;
    }
    out_tm->fWday = wday;

    /* self->fMsec is absolutely positive */
    SII_ASSERT(self->fMsec >= 0 && self->fMsec < FDateTime_MSECS_PER_DAY);
    msecs = self->fMsec;
    out_tm->fHour = msecs / FDateTime_MSECS_PER_HOUR;
    msecs -= out_tm->fHour * FDateTime_MSECS_PER_HOUR;
    out_tm->fMin = msecs / FDateTime_MSECS_PER_MIN;
    msecs -= out_tm->fMin * FDateTime_MSECS_PER_MIN;
    out_tm->fSec = msecs / FDateTime_MSECS_PER_SEC;
    out_tm->fMsec = msecs - out_tm->fSec * FDateTime_MSECS_PER_SEC;
}

/*
    The specification of FDateTime_RegionTmStruct().

    * The self is based on UTC. The out_tm is based on region.
*/
void
FDateTime_RegionTmStruct(FDateTime *self, sii_tm_struct *out_tm)
{
    FDateTime dt;

    dt = *self;
    dt.fMsec -= FDateTime_TZOffset() * FDateTime_MSECS_PER_MIN;
    FDateTime_AdjustDateTime(&dt);
    FDateTime_UTCTmStruct(&dt, out_tm);
}

/*
    The specification of FDateTime_UTCDateTime().

    * The self is based on UTC. The in_tm is based on UTC, too.

    * The fWday and fYday members of the in_tm are ignored.

    * The other members of the in_tm are permit to have unnormalized values outside of
      their normal ranges.

    * The members of the in_tm are not corrected like mktime().
*/
void
FDateTime_UTCDateTime(FDateTime *self, sii_tm_struct *in_tm)
{
    sii_int year, mon, day, msec, a, b;

    mon = in_tm->fMon;
    if (mon >= 12) {
        year = mon / 12;
        mon -= year * 12;
    } else if (mon < 0) {
        year = -((-1 - mon) / 12 + 1);
        mon -= year * 12;
    } else {
        year = 0;
    }
    year += in_tm->fYear;
    day = FDateTime_DaysFromYear(year) + cFDateTime_BeginDaysOfMonth[FDateTime_InLeapYear(year)][mon] + in_tm->fMday - 1;

    a = in_tm->fHour;
    if (a >= FDateTime_HOURS_PER_DAY) {
        b = a / FDateTime_HOURS_PER_DAY;
        msec = (a - b * FDateTime_HOURS_PER_DAY) * FDateTime_MSECS_PER_HOUR;
    } else if (a < 0) {
        b = -((-1 - a) / FDateTime_HOURS_PER_DAY + 1);
        msec = (a - b * FDateTime_HOURS_PER_DAY) * FDateTime_MSECS_PER_HOUR;
    } else {
        b = 0;
        msec = a * FDateTime_MSECS_PER_HOUR;
    }
    day += b;

    a = in_tm->fMin;
    if (a >= FDateTime_MINS_PER_DAY) {
        b = a / FDateTime_MINS_PER_DAY;
        msec += (a - b * FDateTime_MINS_PER_DAY) * FDateTime_MSECS_PER_MIN;
    } else if (a < 0) {
        b = -((-1 - a) / FDateTime_MINS_PER_DAY + 1);
        msec += (a - b * FDateTime_MINS_PER_DAY) * FDateTime_MSECS_PER_MIN;
    } else {
        b = 0;
        msec += a * FDateTime_MSECS_PER_MIN;
    }
    day += b;

    a = in_tm->fSec;
    if (a >= FDateTime_SECS_PER_DAY) {
        b = a / FDateTime_SECS_PER_DAY;
        msec += (a - b * FDateTime_SECS_PER_DAY) * FDateTime_MSECS_PER_SEC;
    } else if (a < 0) {
        b = -((-1 - a) / FDateTime_SECS_PER_DAY + 1);
        msec += (a - b * FDateTime_SECS_PER_DAY) * FDateTime_MSECS_PER_SEC;
    } else {
        b = 0;
        msec += a * FDateTime_MSECS_PER_SEC;
    }
    day += b;

    a = in_tm->fMsec;
    if (a >= FDateTime_MSECS_PER_DAY) {
        b = a / FDateTime_MSECS_PER_DAY;
        msec += (a - b * FDateTime_MSECS_PER_DAY);
    } else if (a < 0) {
        b = -((-1 - a) / FDateTime_MSECS_PER_DAY + 1);
        msec += (a - b * FDateTime_MSECS_PER_DAY);
    } else {
        b = 0;
        msec += a;
    }
    day += b;

    if (msec >= FDateTime_MSECS_PER_DAY) {
        b = msec / FDateTime_MSECS_PER_DAY;
        msec -= b * FDateTime_MSECS_PER_DAY;
        day += b;
    }
    self->fDay = day;
    self->fMsec = msec;
}

/*
    The specification of FDateTime_RegionDateTime().

    * The in_tm is based on region. The self is based on UTC.

    * The Others are the same as FDateTime_UTCDateTime().
*/
void
FDateTime_RegionDateTime(FDateTime *self, sii_tm_struct *in_tm)
{
    FDateTime_UTCDateTime(self, in_tm);
    self->fMsec += FDateTime_TZOffset() * FDateTime_MSECS_PER_MIN;
    FDateTime_AdjustDateTime(self);
}

/*
    The specification of FDateTime_Cmp().

    * This function compares self with other. If it corresponds to the condition of
      in_mode, sii_true is returned. Otherwise, sii_false is returned.

    * The following function is provided as a macro.
        sii_bool FDateTime_CmpLessThan(FDateTime *self, FDateTime *other)
        sii_bool FDateTime_CmpGreaterThan(FDateTime *self, FDateTime *other)
        sii_bool FDateTime_CmpLessThanEqual(FDateTime *self, FDateTime *other)
        sii_bool FDateTime_CmpGreaterThanEqual(FDateTime *self, FDateTime *other)
        sii_bool FDateTime_CmpEqual(FDateTime *self, FDateTime *other)
        sii_bool FDateTime_CmpNotEqual(FDateTime *self, FDateTime *other)
*/
sii_bool
FDateTime_Cmp(FDateTime *self, FDateTime *other, sii_int in_mode)
{
    sii_int k; /* -1 means self < other. 0 means self == other. 1 means self > other. */

    if (self->fDay < other->fDay) {
        k = -1;
    } else if (self->fDay > other->fDay) {
        k = 1;
    } else {
        if (self->fMsec < other->fMsec) {
            k = -1;
        } else if (self->fMsec > other->fMsec) {
            k = 1;
        } else {
            k = 0;
        }
    }

    switch (in_mode) {
    case FDateTime_CMP_LESS_THAN: /* < */
        return (sii_bool)(k == -1);
    case FDateTime_CMP_GREATER_THAN: /* > */
        return (sii_bool)(k == 1);
    case FDateTime_CMP_LESS_THAN_EQUAL: /* <= */
        return (sii_bool)(k == -1 || k == 0);
    case FDateTime_CMP_GREATER_THAN_EQUAL: /* >= */
        return (sii_bool)(k == 1 || k == 0);
    case FDateTime_CMP_EQUAL: /* == */
        return (sii_bool)(k == 0);
    case FDateTime_CMP_NOT_EQUAL: /* != */
        return (sii_bool)(k != 0);
    default:
        SII_ASSERT(sii_false);
        return sii_false;
    }
}

/*
    The specification of FDateTime_OffsetSec().

    * The self is based on UTC.

    * Note that an overflow or an underflow are *NOT* considered.
*/
void
FDateTime_OffsetSec(FDateTime *self, sii_int in_sec)
{
    if (in_sec > 0) {
        self->fDay += in_sec / FDateTime_SECS_PER_DAY;
        self->fMsec += (in_sec % FDateTime_SECS_PER_DAY) * FDateTime_MSECS_PER_SEC;
    } else {
        in_sec = -in_sec;
        self->fDay -= in_sec / FDateTime_SECS_PER_DAY;
        self->fMsec -= (in_sec % FDateTime_SECS_PER_DAY) * FDateTime_MSECS_PER_SEC;
    }
    FDateTime_AdjustDateTime(self);
}

/*
    The specification of FDateTime_DiffSec().

    * returns self - other. A unit is sec. A quotient is truncated toward 0.

    * Note that an overflow or an underflow are *NOT* considered.
*/
sii_int
FDateTime_DiffSec(FDateTime *self, FDateTime *other)
{
    FDateTime *tmp;
    sii_bool negative = sii_false;
    sii_int sec;

    if (FDateTime_CmpLessThan(self, other)) {
        /* swap self and other, set negative */
        negative = sii_true;
        tmp = other;
        other = self;
        self = tmp;
    }
    sec = (self->fDay - other->fDay) * FDateTime_SECS_PER_DAY + (self->fMsec - other->fMsec) / FDateTime_MSECS_PER_SEC;
    return negative ? -sec : sec;
}

/*
    The specification of FDateTime_Format().

    * This function is similar to strftime(). But, some of the conversion specifiers are
      being removed, added and changed.

        removed : %c, %U, %W, %x, %X
        changed : %a, %A, %b, %B, %p, %Z
        added   : %E, %F, %z

    * Ordinary characters appearing in the in_format are copied to the in_s. Conversion
      specifiers are introduced by a % character, and are replaced in the in_s as follows:

        %a - abbreviated week-day name [Sun,Mon,...]
        %A - full week-day name [Sunday,Monday,...]
        %b - abbreviated month name [Jan,Feb,...]
        %B - full month name [January,February,...]
        %d - month-day as a decimal number [1-28,29,30,31]
        %E - year as a decimal number with a century, and added B.C. if necessary
        %F - millisecond as a decimal number [0-999]
        %H - hour as a decimal number using a 24-hour clock [0-23]
        %I - hour as a decimal number using a 12-hour clock [1-12]
        %j - year-day as a decimal number [0-364,365]
        %m - month as a decimal number [1-12]
        %M - minute as a decimal number [0-59]
        %p - either AM or PM according to the given time value.
        %S - second as a decimal number [0-59]
        %w - week-day as a decimal number, Sunday being 0 [0-6]
        %y - year as a decimal number without a century [00-99]
        %Y - year as a decimal number with a century
        %z - time-zone offset as sign and "hh:mm" format
        %Z - time-zone offset as a decimal number
        %% - a literal '%' character

    * When a # charcter is put in front of the coversion specifiers as follows,
      unnecessary 0 from the head is removed. It is ignored in the case of others.

        %#d, %#F, %#H, %#I, %#j, %#m, %#M, %#S, %#y

    * When a # charcter is put in front of the coversion specifiers as follows,
      put 'Z' if timezone offset is zero. It is ignored in the case of others.

        %#z, %#Z

    * The in_maxsize can be used to specify the maximum number of characters to be stored
      in the in_s, including the terminating null character. The return value is the number
      of characters placed in the in_s, not including the terminating null character. If
      the return value is zero, it means that size of the out_s is too small and contents
      of the out_s are ineffective.

    * If the out_s is sii_nil, this function does not actually write anything, but instead
      returns the number of characters it would have written.

    * The following is the typical example of the in_format.

        "%A, %d-%b-%y %H:%M:%S GMT%Z"   --- rfc850 old HTTP format
        "%a, %d %b %Y %H:%M:%S GMT%Z"   --- rfc1123 HTTP format
        "%a %b %d %H:%M:%S %Y"          --- ctime, asctime format
        "%Y%m%dT%H%M%S%#z"              --- ISO8601 compact format
        "%Y-%m-%dT%H:%M:%S%#z"          --- ISO8601 format compatible with W3C DTF and rfc3339
        "%a %b %#d %H:%M:%S UTC%Z %E"   --- Date.toString() of IE JScript format.
        "%a %b %d %H:%M:%S GMT%Z %Y"    --- Date.toString() of Mozilla JavaScript format.
*/
sii_int
FDateTime_Format(sii_wchar *out_s, sii_int in_maxsize, sii_wchar *in_format, sii_tm_struct *in_tm)
{
    /*  Caution : Don't write in the out_s directly except the terminating null character.
        Use FDateTime_OutputChar(), FDateTime_OutputStr() or FDateTime_OutputNum(). */

    sii_int rest;
    sii_bool sharp;
    sii_int n;
    sii_wchar *s;
    sii_char c;

    if (out_s) {
        rest = in_maxsize;
    } else {
        rest = 0;
    }

    while (out_s == sii_nil || rest > 0) {
        switch (*in_format) {
        case '\0': /* found the end of format string */
            goto exit;
        case '%': /* found % character */
            in_format++;
            if (*in_format == '#') { /* found # character */
                sharp = sii_true;
                in_format++;
            } else { /* not found # character */
                sharp = sii_false;
            }
            switch (*in_format++) {
            case '\0': /* found the end of format string */
                goto exit;
            case 'a': /* output abbreviated week-day name */
                FDateTime_OutputStr(FDateTime_GET_TOKEN_NAME_WEEKDAY(in_tm->fWday), 3, &rest, &out_s);
                break;
            case 'A': /* output full week-day name */
                FDateTime_OutputStr(FDateTime_GET_TOKEN_NAME_WEEKDAY(in_tm->fWday), SII_INT_MAX, &rest, &out_s);
                break;
            case 'b': /* output abbreviated month name */
                FDateTime_OutputStr(FDateTime_GET_TOKEN_NAME_MONTH(in_tm->fMon), 3, &rest, &out_s);
                break;
            case 'B': /* output full month name */
                FDateTime_OutputStr(FDateTime_GET_TOKEN_NAME_MONTH(in_tm->fMon), SII_INT_MAX, &rest, &out_s);
                break;
            case 'd': /* output day of the month as a decimal number */
                FDateTime_OutputNum(in_tm->fMday, 2, sharp, &rest, &out_s);
                break;
            case 'E': /* output year as a decimal number with a century */
                /*  If year is negative or zero, B.C. string is added backward.
                    If year is positive, A.D. string is not added backward. */
                if (in_tm->fYear > 0) {
                    FDateTime_OutputNum(in_tm->fYear, -1, sharp, &rest, &out_s);
                } else {
                    n = -in_tm->fYear + 1;
                    FDateTime_OutputNum(n, -1, sharp, &rest, &out_s);
                    FDateTime_OutputChar(' ', &rest, &out_s);
                    FDateTime_OutputStr(FDateTime_GET_TOKEN_NAME_BCAD(0), SII_INT_MAX, &rest, &out_s);
                }
                break;
            case 'F': /* output millisecond as a decimal number */
                FDateTime_OutputNum(in_tm->fMsec, 3, sharp, &rest, &out_s);
                break;
            case 'H': /* output hour as a decimal number using a 24-hour clock */
                FDateTime_OutputNum(in_tm->fHour, 2, sharp, &rest, &out_s);
                break;
            case 'I': /* output hour as a decimal number using a 12-hour clock */
                /* midnight is 12:00 AM, midday is 12:00 PM */
                n = in_tm->fHour % 12;
                if (n == 0) {
                    n = 12;
                }
                FDateTime_OutputNum(n, 2, sharp, &rest, &out_s);
                break;
            case 'j': /* output day of the year as a decimal number */
                FDateTime_OutputNum(in_tm->fYday, 3, sharp, &rest, &out_s);
                break;
            case 'm': /* output month as a decimal number */
                /* 1 means January, so in_date->mon + 1 */
                FDateTime_OutputNum(in_tm->fMon + 1, 2, sharp, &rest, &out_s);
                break;
            case 'M': /* output minute as a decimal number */
                FDateTime_OutputNum(in_tm->fMin, 2, sharp, &rest, &out_s);
                break;
            case 'p': /* output either AP or PM */
                /* midday is 12:00 PM */
                if (in_tm->fHour < 12) {
                    s = FDateTime_GET_TOKEN_NAME_AMPM(0);
                } else {
                    s = FDateTime_GET_TOKEN_NAME_AMPM(1);
                }
                FDateTime_OutputStr(s, SII_INT_MAX, &rest, &out_s);
                break;
            case 'S': /* output second as a decimal number */
                FDateTime_OutputNum(in_tm->fSec, 2, sharp, &rest, &out_s);
                break;
            case 'w': /* output day of the week as a decimal, Sunday being 0 */
                FDateTime_OutputNum(in_tm->fWday, 1, sharp, &rest, &out_s);
                break;
            case 'y': /* output year as a decimal number without a century */
                /* If year is negative, minus is added at head. */
                FDateTime_OutputNum(in_tm->fYear, 2, sharp, &rest, &out_s);
                break;
            case 'Y': /* output year as a decimal number with a century */
                /* If year is negative, minus is added at head. */
                FDateTime_OutputNum(in_tm->fYear, -1, sharp, &rest, &out_s);
                break;
            case 'z': /* output time-zone offset as sign and "hh:mm" format */
                n = FDateTime_TZOffset();
                if (n == 0) {
                    if (!sharp) {
                        break;
                    }
                    c = 'Z';
                } else if (n > 0) {
                    c = '-';
                } else {
                    c = '+';
                    n = -n;
                }
                FDateTime_OutputChar(c, &rest, &out_s);
                if (n != 0) {
                    FDateTime_OutputNum((n / FDateTime_MINS_PER_HOUR), 2, sii_false, &rest, &out_s);
                    FDateTime_OutputChar(':', &rest, &out_s);
                    FDateTime_OutputNum((n % FDateTime_MINS_PER_HOUR), 2, sii_false, &rest, &out_s);
                }
                break;
            case 'Z': /* output time-zone offset as a sign and a decimal number */
                n = FDateTime_TZOffset();
                if (n == 0) {
                    if (!sharp) {
                        break;
                    }
                    c = 'Z';
                } else if (n > 0) {
                    c = '-';
                } else {
                    c = '+';
                    n = -n;
                }
                FDateTime_OutputChar(c, &rest, &out_s);
                if (n != 0) {
                    n = (n / FDateTime_MINS_PER_HOUR) * 100 + n % FDateTime_MINS_PER_HOUR;
                    FDateTime_OutputNum(n, 4, sii_false, &rest, &out_s);
                }
                break;
            case '%': /* output a literal % character */
                FDateTime_OutputChar('%', &rest, &out_s);
                break;
            /* The following are being supported with strftime(). But it isn't supported. */
            case 'c': /* proper expression of date and time */
            case 'U': /* number of year-week(start is Sun) */
            case 'W': /* number of year-week(start is Mon) */
            case 'x': /* proper expression of date */
            case 'X': /* proper expression of time */
                break;
            default: /* ignored */
                break;
            }
            break;
        default: /* output as is */
            FDateTime_OutputChar(*in_format++, &rest, &out_s);
            break;
        }
    }

exit:
    if (out_s == sii_nil) {
        return -rest;
    } else if (rest > 0) {
        *out_s = '\0';
        return in_maxsize - rest;
    } else {
        return 0;
    }
}

/*
    The specification of FDateTime_Parse().

    * If in_s is injustice, self is ineffective, and sii_false is returned.
      If in_s is justice, self is effective, and sii_true is returned.

    * The following date-time formats can be interpreted.

        17-Feb-94 10:03:55      --- rfc850 old HTTP format
        94/2/17 10:03:55        --- ??? (Year should be beyond 70.)
        94/Feb/17 10:03:55      --- ??? (Year should be beyond 70.)
        2/17/94 10:03:55        --- ???
        Feb/17/94 10:03:55      --- ???
        94 Feb 17 10:03:55      --- ??? (Year should be beyond 70.)
        Feb 17 10:03:55 1994    --- ctime, asctime format
        17 Feb 1994 10:03:55    --- rfc1123 HTTP format
        19940217T100355         --- ISO8601 compact format
        1994-02-17T10:03:55     --- ISO8601 format compatible with W3C DTF and rfc3339
        1994-02-17 10:03:55     --- another rfc3339 format
        1994-Feb-17 10:03:55    --- ???
        94 Feb 10:03:55 17      --- broken ??? (Year should be beyond 70.)
        94 10:03:55 Feb 17      --- broken ??? (Year should be beyond 70.)
        10:03:55 94 Feb 17      --- broken ??? (Year should be beyond 70.)
        Feb 17 1994 10:03:55    --- broken ctime, asctime format
        Feb 10:03:55 17 1994    --- broken ctime, asctime format
        10:03:55 Feb 17 1994    --- broken ctime, asctime format
        17 Feb 10:03:55 1994    --- broken rfc1123 HTTP format
        17 10:03:55 Feb 1994    --- broken rfc1123 HTTP format
        10:03:55 17 Feb 1994    --- broken rfc1123 HTTP format


    * The following date-time formats and more are mistaken, or can't be interpreted.

        2-17-1994 10:03:55      --- ???
        Feb-17-1994 10:03:55    --- ???
        17-2-1994 10:03:55      --- ???
        17/2/1994 10:03:55      --- ???
        17/Feb/1994 10:03:55    --- common logfile format
        1994 2 17  10:03:55     --- ???
        2 17 1994 10:03:55      --- ???
        17 2 1994 10:03:55      --- ???

    * The inside of () is recognized with all the formats as a comment.
      The nest of comment is permitted, too.

    * white-space and comma are recognized as a delimited character with all the formats.

    * When year is under 100, year is corrected with all the formats.
      The way of correcting is specified in the 4th argument flags.

        FDateTime_YEAR_CORRECT_STATIC  : added 1900 simply(the same as JavaScript).

        FDateTime_YEAR_CORRECT_DYNAMIC : corrected within 80 before and 19 after
                                         the current year(the same as Java).

    * When time-zone isn't specifed in in_s, if FDateTime_TZ_AS_UTC is specified in
      the 4th argument flags, it's treated as UTC. Otherwize it's treated as region.

    * The following time-zone offset can be recognized with all the formats.

        +hhmm  +hh  +hh:mm  -hhmm  -hh  -hh:mm

    * All hour, minute and second can be omitted with all the formats.
      Or, only second can be omitted with all the formats.
      In the case of them, an omitted thing is handled as 0.

    * When more than two characters match(no case sensitive and except period), a token is
      recognized with all the formats. Note that Ju is evaluated as July, not June.

    * The following time-zone area can be recognized with all the formats.
      But, when time-zone offset exists, it is ignored except for GMT, UT and UTC.

        GMT  UT  UTC  EST  EDT  CST  CDT  MST  MDT  PST  PDT  JST

    * A week-day can be omitted with all the formats. Even if it exists, it is ignored.

    * AM, A.M., PM and P.M. can be recognized with all the formats.
      12:00 PM and 0:00 PM are evaluated as midday.
      12:00 AM and 0:00 AM are evaluated as midnight.

    * AD, A.D., BC and B.C. can be recognized with all the formats.
      In this case, year isn't corrected.

*/
sii_bool
FDateTime_Parse(FDateTime *self, sii_wchar *in_s, sii_int in_len, sii_int in_flag)
{
    sii_int pos, n, nest, start, i, j, len, periods, digits;
    sii_int cur_c, prev_c;
    sii_wchar *token;
    sii_int tz_offset, tz_area;
    sii_bool found_tz_offset, found_tz_area;
    sii_bool next_not_year, next_not_sec, next_not_tz_offset, next_tz_offset_min, next_frac;
    sii_bool auto_detected_year;
    sii_int am_pm, bc_ad;
    sii_int year, mon, mday, hour, min, sec, msec;
    sii_tm_struct tm;

    tz_offset = tz_area = 0; /* to please picky compiler */

    pos = 0;
    prev_c = ' ';
    found_tz_offset = sii_false;
    found_tz_area = sii_false;
    next_not_year = sii_false;
    next_not_sec = sii_false;
    next_not_tz_offset = sii_false;
    next_tz_offset_min = sii_false;
    next_frac = sii_false;
    auto_detected_year = sii_false;
    am_pm = -1;
    bc_ad = -1;
    year = -1;
    mon = -1;
    mday = -1;
    hour = -1;
    min = -1;
    sec = -1;
    msec = -1;

    while (pos < in_len) {
        cur_c = in_s[pos++];

        /* white-space */
        if (cur_c <= ' ') {
            continue;

        /* delimited characters */
        } else if (cur_c == ',' || cur_c == '+' || cur_c == '-' || cur_c == ':' || cur_c == '/' || cur_c == '.') {
            prev_c = cur_c;
            continue;

        /* comments */
        } else if (cur_c == '(') {
            nest = 0;
            while (pos < in_len) {
                cur_c = in_s[pos++];
                if (cur_c == ')') {
                    if (--nest < 0) {
                        break;
                    }
                } else if (cur_c == '(') {
                    nest++;
                }
            }

        /* numbers */
        } else if (cur_c < 128 && (i = sii_uc_ctoi(cur_c)) < 10) {
            n = digits = 0;
            for (;;) {
                digits++;
                if (!next_frac) {
                    n = n * 10 + i;
                } else {
                    switch (digits) {
                    case 1:
                        n += i * 10000;
                        break;
                    case 2:
                        n += i * 1000;
                        break;
                    case 3:
                        n += i * 100;
                        break;
                    case 4:
                        n += i * 10;
                        break;
                    case 5:
                        n += i;
                        break;
                    default:
                        break;
                    }
                }
                if (pos >= in_len)
                    break;
                cur_c = in_s[pos];
                if (cur_c >= 128 || (i = sii_uc_ctoi(cur_c)) >= 10) {
                    break;
                }
                pos++;
            }
            while (pos < in_len) {
                cur_c = in_s[pos];
                if (cur_c > ' ') {
                    break;
                }
                pos++;
            }
            if (pos >= in_len || (cur_c != ':' && cur_c != ',' && cur_c != '/' && cur_c != '-' && cur_c != '.' && cur_c != 'T' && cur_c != 't')) {
                cur_c = ' ';
            }

            if ((prev_c == '+' || prev_c == '-') && !next_not_tz_offset) {
                if (n < 24) { /* e.g. GMT-9 */
                    tz_offset = n * FDateTime_MINS_PER_HOUR;
                } else { /* e.g. GMT-0900 */
                    tz_offset = (n / 100) * FDateTime_MINS_PER_HOUR + n % 100;
                }
                if (prev_c == '+') {
                    tz_offset = -tz_offset;
                }
                found_tz_offset = sii_true;
                if (cur_c == ':') { /* e.g. GMT-09:30 */
                    next_tz_offset_min = sii_true;
                    if (tz_offset == 0 && prev_c == '+') {
                        tz_offset = -1; /* e.g. GMT+00:30 */
                    }
                }
            } else if (next_tz_offset_min) {
                if (tz_offset >= 0) { /* e.g. GMT-09:30 */
                    tz_offset += n;
                } else {
                    if (tz_offset == -1) { /* e.g. GMT+00:30 */
                        tz_offset = -n;
                    } else { /* e.g. GMT+09:30 */
                        tz_offset -= n;
                    }
                }
                next_tz_offset_min = sii_false;
            } else if (next_frac) {
                if (next_not_sec) {
                    n *= FDateTime_SECS_PER_MIN;
                    sec = n / 100000;
                    msec = (n / 100) % 1000;
                } else {
                    msec = n / 100;
                }
                next_frac = sii_false;
            } else if (year < 0 && (n >= 70 || (mon >= 0 && mday >= 0 && !next_not_year && cur_c != ':'))) {
                if (digits >= 6 && (cur_c == 'T' || cur_c == 't')) {
                    mday = n % 100;
                    mon = ((n / 100) % 100) - 1;
                    year = n / 10000;
                } else {
                    year = n;
                    if(year >= 70 && mon < 0) {
                        auto_detected_year = sii_true;
                    }
                }
                if (cur_c != '-' || mon >= 0 || mday >= 0) {
                    next_not_tz_offset = sii_false;
                } else {
                    next_not_tz_offset = sii_true;
                }
            } else if (prev_c == '-' && next_not_tz_offset) {
                if (mday >= 0) {
                    goto error_exit;
                }
                if (mon < 0) {
                    mon = n - 1;
                } else {
                    mday = n;
                }
                if (cur_c != '-') {
                    next_not_tz_offset = sii_false;
                }
            } else if (cur_c == ':') {
                if (hour < 0) {
                    next_not_year = sii_true;
                    hour = n;
                } else if (min < 0) {
                    next_not_year = sii_true;
                    min = n;
                } else if (sec < 0) {
                    next_not_year = sii_false;
                    sec = n;
                } else {
                    goto error_exit;
                }
            } else if (cur_c == '/') {
                if (mon < 0) {
                    if (auto_detected_year && n >= 70) {
                        goto error_exit; /* this behavior is same as Mozilla JavaScript */
                    }
                    mon = n - 1;
                } else if (mday < 0) {
                    mday = n;
                } else {
                    goto error_exit;
                }
            } else {
                if (year >= 0 && mon >= 0 && mday >= 0 && hour < 0 && min < 0 && sec < 0) {
                    next_not_year = sii_false;
                    switch (digits) {
                    case 4:
                        next_not_sec = sii_true;
                        n *= 100;
                        /* fall through */
                    case 6:
                        sec = n % 100;
                        min = (n / 100) % 100;
                        hour = n / 10000;
                        break;
                    default:
                        goto error_exit;
                    }
                    if (cur_c == '.') {
                        next_frac = sii_true;
                    }
                } else if (hour >= 0 && min < 0) {
                    next_not_year = sii_false;
                    min = n;
                    next_not_sec = sii_true;
                    if (cur_c == '.') {
                        next_frac = sii_true;
                    }
                } else if (hour >= 0 && min >= 0 && sec < 0 && !next_not_sec) {
                    next_not_year = sii_false;
                    sec = n;
                    if (cur_c == '.') {
                        next_frac = sii_true;
                    }
                } else {
                    if (mday >= 0) {
                        goto error_exit;
                    }
                    mday = n;
                    if (mon < 0 && year < 0 && cur_c == '-') {
                        next_not_tz_offset = sii_true;
                    }
                }
            }

        /* continued characters */
        } else {
            start = pos - 1;
            periods = 0;
            while (pos < in_len) {
                cur_c = in_s[pos];
                if (cur_c >= 128 || !(sii_uc_isalpha_latin1(cur_c) || cur_c == '.')) {
                    break;
                }
                if (cur_c == '.') {
                    periods++;
                }
                pos++;
            }
            len = pos - start;
            /*  If more than two characters match, it is valid.
                But, periods aren't included. Because "A." is mistaken in "AM". */
            if (len >= 2 + periods) {
                i = SII_ARRAYSIZE(cFDateTime_TokenInfo);
                while (--i >= 0) {
                    token = (sii_wchar *)cFDateTime_TokenInfo[i].fPtr;
                    for (j = 0; j < len; j++) {
                        cur_c = in_s[start + j];
                        if (cur_c >= 128 || sii_uc_toupper_latin1(cur_c) != sii_uc_toupper_latin1(token[j])) {
                            break;
                        }
                    }
                    if (j == len) {
                        break;
                    }
                }
                if (i < 0) {
                    goto error_exit;
                }
                switch (cFDateTime_TokenInfo[i].fType) {
                case FDateTime_TOKEN_TYPE_AMPM:
                    am_pm = cFDateTime_TokenInfo[i].fValue;
                    break;
                case FDateTime_TOKEN_TYPE_WEEKDAY:
                    /* do nothing */
                    break;
                case FDateTime_TOKEN_TYPE_MONTH:
                    if (mon >= 0) {
                        goto error_exit;
                    }
                    mon = cFDateTime_TokenInfo[i].fValue;
                    break;
                case FDateTime_TOKEN_TYPE_TZAREA:
                    tz_area = cFDateTime_TokenInfo[i].fValue;
                    found_tz_area = sii_true;
                    break;
                case FDateTime_TOKEN_TYPE_BCAD:
                    bc_ad = cFDateTime_TokenInfo[i].fValue;
                    break;
                default:
                    SII_ASSERT(sii_false);
                    break;
                }
            } else if (periods == 0 && len == 1) {
                if ((in_s[start] == 'T' || in_s[start] == 't') && year >= 0 && mon >= 0 && mday >= 0) {
                    /* do nothing */
                } else if ((in_s[start] == 'Z' || in_s[start] == 'z') && hour >= 0 && min >= 0) {
                    tz_offset = 0;
                    found_tz_offset = sii_true;
                } else {
                    goto error_exit;
                }
            } else {
                goto error_exit;
            }
        }

        prev_c = ' ';
    }

    /* year, month and month-day can't be omitted. */
    if (year < 0 || mon < 0 || mday < 0) {
        goto error_exit;
    }

    /*  All hour, minute and second can be omitted. second and millisecond can be omitted too.
        In the case of them, an omitted thing is handled as 0. */
    if (hour < 0) {
        hour = 0;
        min = 0;
        sec = 0;
        msec = 0;
    } else if (sec < 0) {
        sec = 0;
        msec = 0;
    } else if (msec < 0) {
        msec = 0;
    }

    if (am_pm != -1) {
        if (hour > 12) {
            goto error_exit;
        }
        if (am_pm == 1) { /* PM */
            /* 12:00 PM and 0:00 PM are evaluated as midday. */
            if (hour != 12) {
                hour += 12;
            }
        } else { /* AM */
            /* 12:00 AM and 0:00 AM are evaluated as midnight. */
            if (hour == 12) {
                hour = 0;
            }
        }
    }

    if (bc_ad == -1) {
        if (year < 100) {
            if (in_flag & FDateTime_YEAR_CORRECT_STATIC) {
                /* added 1900 simply(the same as JavaScript). */
                year += 1900;
            } else if (in_flag & FDateTime_YEAR_CORRECT_DYNAMIC) {
                if (sii_peer_datetime_get_current_datetime(&tm.fYear, &tm.fMon, &tm.fMday,
                        &tm.fHour, &tm.fMin, &tm.fSec, &tm.fMsec) == SII_E_OK) {
                    /*  corrected within 80 before and 19 after the current year(the same as Java). */
                    SII_ASSERT(tm.fYear >= 100);
                    year += tm.fYear - (tm.fYear % 100);
                    if (year < tm.fYear - 80) {
                        year += 100;
                    } else if (year > tm.fYear + 19) {
                        year -= 100;
                    }
                } else {
                    /*  Ugh!: Nothing can be done. Under 90 is corrected the 2000's. Beyond 90 is corrected the 1900's. */
                    if (year < 90) {
                        year += 2000;
                    } else {
                        year += 1900;
                    }
                }
            }
        }
    } else if (bc_ad == 0) { /* BC (0 means BC 1, -1 means BC 2, ...) */
        year = -year + 1;
    } else { /* AD */
        SII_ASSERT(bc_ad == 1);
        /* do nothing */
    }

    if (found_tz_offset) {
        min += tz_offset;
    } else {
        /*  time-zone area is ignored when there is time-zone offset. e.g. EST-0100 is evaluated as GMT-0100.   */
        if (found_tz_area) {
            min += tz_area;
        }
    }

    tm.fYear = year;
    tm.fMon = mon;
    tm.fMday = mday;
    tm.fHour = hour;
    tm.fMin = min;
    tm.fSec = sec;
    tm.fMsec = msec;

    if (found_tz_offset || found_tz_area || (in_flag & FDateTime_TZ_AS_UTC)) {
        FDateTime_UTCDateTime(self, &tm);
    } else {
        /*  When it has neither time-zone offset nor time-zone area, it is handled as region time. */
        FDateTime_RegionDateTime(self, &tm);
    }

    return sii_true;

error_exit:
    return sii_false;
}

/*
    The specification of FDateTime_ParseW3CDTF().

    * The formats are according to http://www.w3.org/TR/NOTE-datetime

    * If in_s is injustice, self is ineffective, and sii_false is returned.
      If in_s is justice, self is effective, and sii_true is returned.

    * When time-zone isn't specifed in in_s, if FDateTime_TZ_AS_UTC is specified in
      the 4th argument flags, it's treated as UTC. Otherwize it's treated as region.

    * The omitted date and time are treated as 0:00:00 on January 1.
*/
sii_bool
FDateTime_ParseW3CDTF(FDateTime *self, sii_wchar *in_s, sii_int in_len, sii_int in_flag)
{
    sii_int pos, digit, tzoffset, tz_hour, tz_min, c0, c1, c2, c3, c4, c5;
    sii_bool as_region;
    sii_tm_struct tm;

    tm.fYear = tm.fMon = tm.fHour = tm.fMin = tm.fSec = tm.fMsec = 0;
    tm.fMday = 1;
    pos = 0;
    tzoffset = 0;

    as_region = (sii_bool)((in_flag & FDateTime_TZ_AS_UTC) == 0);

    /* Year : digits are 4. */
    if (in_len < 4) {
        goto error_exit;
    }
    c0 = in_s[pos++]; c1 = in_s[pos++]; c2 = in_s[pos++]; c3 = in_s[pos++];
    if (c0 >= 128 || (c0 = sii_uc_ctoi(c0)) >= 10 || c1 >= 128 || (c1 = sii_uc_ctoi(c1)) >= 10 ||
            c2 >= 128 || (c2 = sii_uc_ctoi(c2)) >= 10 || c3 >= 128 || (c3 = sii_uc_ctoi(c3)) >= 10) {
        goto error_exit;
    }
    tm.fYear = c0 * 1000 + c1 * 100 + c2  * 10 + c3;
    if (in_len == pos) {
        goto normal_exit;
    }
    if (in_s[pos++] != '-') {
        goto error_exit;
    }

    /* Month : digits are 2. */
    if (in_len < pos + 2) {
        goto error_exit;
    }
    c0 = in_s[pos++]; c1 = in_s[pos++];
    if (c0 >= 128 || (c0 = sii_uc_ctoi(c0)) >= 10 || c1 >= 128 || (c1 = sii_uc_ctoi(c1)) >= 10) {
        goto error_exit;
    }
    tm.fMon = c0 * 10 + c1 - 1;
    if (tm.fMon < 0 || tm.fMon > 11) {
        goto error_exit;
    }
    if (in_len == pos) {
        goto normal_exit;
    }
    if (in_s[pos++] != '-') {
        goto error_exit;
    }

    /* Mday : digits are 2. */
    if (in_len < pos + 2) {
        goto error_exit;
    }
    c0 = in_s[pos++]; c1 = in_s[pos++];
    if (c0 >= 128 || (c0 = sii_uc_ctoi(c0)) >= 10 || c1 >= 128 || (c1 = sii_uc_ctoi(c1)) >= 10) {
        goto error_exit;
    }
    tm.fMday = c0 * 10 + c1;
    if (tm.fMday < 1 || tm.fMday > cFDateTime_MaxDaysOfMonth[FDateTime_InLeapYear(tm.fYear)][tm.fMon]) {
        goto error_exit;
    }
    if (in_len == pos) {
        goto normal_exit;
    }
    if (in_s[pos++] != 'T') {
        goto error_exit;
    }

    as_region = sii_false; /* There is certainly TZD for a data of the time. */

    /* Hour, Minute : hh:mmZ, hh:mm+ or hh:mm- */
    if (in_len < pos + 6) {
        goto error_exit;
    }
    c0 = in_s[pos++]; c1 = in_s[pos++]; c2 = in_s[pos++]; c3 = in_s[pos++]; c4 = in_s[pos++];
    if (c0 >= 128 || (c0 = sii_uc_ctoi(c0)) >= 10 || c1 >= 128 || (c1 = sii_uc_ctoi(c1)) >= 10 ||
            c2 != ':' ||
            c3 >= 128 || (c3 = sii_uc_ctoi(c3)) >= 10 || c4 >= 128 || (c4 = sii_uc_ctoi(c4)) >= 10) {
        goto error_exit;
    }
    tm.fHour = c0 * 10 + c1;
    if (tm.fHour > 23) {
        goto error_exit;
    }
    tm.fMin = c3 * 10 + c4;
    if (tm.fMin > 59) {
        goto error_exit;
    }
    c0 = in_s[pos++];
    if (c0 == ':') {
        goto parse_sec;
    } else if (c0 == '+' || c0 == '-') {
        goto parse_tzoffset;
    } else if (c0 == 'Z') {
        goto normal_exit;
    }
    goto error_exit;

parse_sec:
    /* Second : ss., ssZ, ss+ or ss-*/
    if (in_len < pos + 3) {
        goto error_exit;
    }
    c0 = in_s[pos++]; c1 = in_s[pos++];
    if (c0 >= 128 || (c0 = sii_uc_ctoi(c0)) >= 10 || c1 >= 128 || (c1 = sii_uc_ctoi(c1)) >= 10) {
        goto error_exit;
    }
    tm.fSec = c0 * 10 + c1;
    if (tm.fSec > 59) {
        goto error_exit;
    }
    c0 = in_s[pos++];
    if (c0 == '.') {
        goto parse_msec;
    } else if (c0 == '+' || c0 == '-') {
        goto parse_tzoffset;
    } else if (c0 == 'Z') {
        goto normal_exit;
    }
    goto error_exit;

parse_msec:
    /* Millisecond */
    digit = 0;
    while (pos < in_len) {
        c0 = in_s[pos++];
        if (c0 >= 128 || (c1 = sii_uc_ctoi(c0)) >= 10) {
            break;
        }
        if (digit < 3) {
            digit++;
            tm.fMsec = tm.fMsec * 10 + c1;
        }
    }
    if (digit == 1) {
        tm.fMsec *= 100;
    } else if (digit == 2) {
        tm.fMsec *= 10;
    } else if (digit != 3) {
        goto error_exit;
    }
    if (pos == in_len && c0 == 'Z') {
        goto normal_exit;
    } else if (c0 == '+' || c0 == '-') {
        goto parse_tzoffset;
    }
    goto error_exit;

parse_tzoffset:
    /* time-zone offset : hh:mm */
    if (in_len < pos + 5) {
        goto error_exit;
    }
    c1 = in_s[pos++]; c2 = in_s[pos++]; c3 = in_s[pos++]; c4 = in_s[pos++]; c5 = in_s[pos++];
    if (c1 >= 128 || (c1 = sii_uc_ctoi(c1)) >= 10 || c2 >= 128 || (c2 = sii_uc_ctoi(c2)) >= 10 ||
            c3 != ':' ||
            c4 >= 128 || (c4 = sii_uc_ctoi(c4)) >= 10 || c5 >= 128 || (c5 = sii_uc_ctoi(c5)) >= 10) {
        goto error_exit;
    }
    tz_hour = c1 * 10 + c2;
    tz_min = c4 * 10 + c5;
    if (tz_hour > 23 || tz_min > 59) {
        goto error_exit;
    }
    tzoffset = tz_hour * 60 + tz_min;
    tm.fMin += c0 == '+' ? -tzoffset : tzoffset;

normal_exit:
    if (as_region) {
        tm.fMin += FDateTime_TZOffset();
    }
    FDateTime_UTCDateTime(self, &tm);
    return sii_true;

error_exit:
    return sii_false;
}

