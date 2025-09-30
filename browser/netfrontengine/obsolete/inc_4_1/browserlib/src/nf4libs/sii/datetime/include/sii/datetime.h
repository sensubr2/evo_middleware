/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_DATETIME_H
#define SII_DATETIME_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

#define FDateTime_MSECS_PER_SEC     1000
#define FDateTime_SECS_PER_MIN      60
#define FDateTime_MINS_PER_HOUR     60
#define FDateTime_HOURS_PER_DAY     24
#define FDateTime_MINS_PER_DAY      (FDateTime_HOURS_PER_DAY * FDateTime_MINS_PER_HOUR)
#define FDateTime_SECS_PER_DAY      (FDateTime_MINS_PER_DAY * FDateTime_SECS_PER_MIN)
#define FDateTime_MSECS_PER_MIN     (FDateTime_MSECS_PER_SEC * FDateTime_SECS_PER_MIN)
#define FDateTime_MSECS_PER_HOUR    (FDateTime_MSECS_PER_MIN * FDateTime_MINS_PER_HOUR)
#define FDateTime_MSECS_PER_DAY     (FDateTime_MSECS_PER_HOUR * FDateTime_HOURS_PER_DAY)

struct FDateTime_ {
    sii_int fDay;  /* days (either backward or forward) since 01 January, 1970 UTC */
    sii_int fMsec; /* milliseconds since midnight [0-86399999] */
};
typedef struct FDateTime_ FDateTime;

struct sii_tm_struct_ {
    sii_int fYear; /* Anno Domini year (0 means BC 1, -1 means BC 2, ...) */
    sii_int fMon;  /* months since January [0-11] */
    sii_int fMday; /* day of the month [1-28,29,30,31] */
    sii_int fWday; /* days since Sunday [0-6] */
    sii_int fYday; /* days since January 1 [0-364,365] */
    sii_int fHour; /* hours since midnight [0-23] */
    sii_int fMin;  /* minutes after the hour [0-59] */
    sii_int fSec;  /* seconds after the minute [0-59] */
    sii_int fMsec; /* milliseconds after the second [0-999] */
};
typedef struct sii_tm_struct_ sii_tm_struct;

/* for in_mode of FDateTime_Cmp(). */
enum {
    FDateTime_CMP_LESS_THAN,            /* < */
    FDateTime_CMP_GREATER_THAN,         /* > */
    FDateTime_CMP_LESS_THAN_EQUAL,      /* <= */
    FDateTime_CMP_GREATER_THAN_EQUAL,   /* >= */
    FDateTime_CMP_EQUAL,                /* == */
    FDateTime_CMP_NOT_EQUAL,            /* != */
    FDateTime_CMP_MODEs
};

#define FDateTime_CmpLessThan(t1, t2)           FDateTime_Cmp((t1), (t2), FDateTime_CMP_LESS_THAN)
#define FDateTime_CmpGreaterThan(t1, t2)        FDateTime_Cmp((t1), (t2), FDateTime_CMP_GREATER_THAN)
#define FDateTime_CmpLessThanEqual(t1, t2)      FDateTime_Cmp((t1), (t2), FDateTime_CMP_LESS_THAN_EQUAL)
#define FDateTime_CmpGreaterThanEqual(t1, t2)   FDateTime_Cmp((t1), (t2), FDateTime_CMP_GREATER_THAN_EQUAL)
#define FDateTime_CmpEqual(t1, t2)              FDateTime_Cmp((t1), (t2), FDateTime_CMP_EQUAL)
#define FDateTime_CmpNotEqual(t1, t2)           FDateTime_Cmp((t1), (t2), FDateTime_CMP_NOT_EQUAL)

/* flags for FDateTime_Parse() */
/* the way of correcting when year is under 100. */
#define FDateTime_YEAR_CORRECT_STATIC   0x00000001  /* added 1900 simply(the same as JavaScript). */
#define FDateTime_YEAR_CORRECT_DYNAMIC  0x00000002  /* corrected within 80 before and 19 after the current year(the same as Java). */
/* treating of time zone when it isn't specifed. */
#define FDateTime_TZ_AS_UTC             0x00000004  /* treat as UTC. */

sii_int FDateTime_TZOffset(void);
sii_bool FDateTime_CurrentDateTime(FDateTime *self);
void FDateTime_UTCTmStruct(FDateTime *self, sii_tm_struct *out_tm);
void FDateTime_RegionTmStruct(FDateTime *self, sii_tm_struct *out_tm);
void FDateTime_UTCDateTime(FDateTime *self, sii_tm_struct *in_tm);
void FDateTime_RegionDateTime(FDateTime *self, sii_tm_struct *in_tm);
sii_bool FDateTime_Cmp(FDateTime *self, FDateTime *other, sii_int in_mode);
void FDateTime_OffsetSec(FDateTime *self, sii_int in_sec);
sii_int FDateTime_DiffSec(FDateTime *self, FDateTime *other);
sii_int FDateTime_Format(sii_wchar *out_s, sii_int in_maxsize, sii_wchar *in_format, sii_tm_struct *in_tm);
sii_bool FDateTime_Parse(FDateTime *self, sii_wchar *in_s, sii_int in_len, sii_int in_flag);
sii_bool FDateTime_ParseW3CDTF(FDateTime *self, sii_wchar *in_s, sii_int in_len, sii_int in_flag);


SII_END_C_LINKAGE

#endif
