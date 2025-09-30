/*
	slim_clib_time.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/token/wekday.h>
#include <slim/private/token/month.h>
#include <slim/private/token/timef.h>

/* macro */

#define SLIM_TIME_DAYS_4YEARS 		(365 * 3 + 366)
#define SLIM_TIME_DAYS_4YEARS_X		(365 * 4)
#define SLIM_TIME_DAYS_100YEARS		(SLIM_TIME_DAYS_4YEARS * 24 + SLIM_TIME_DAYS_4YEARS_X)
#define SLIM_TIME_DAYS_100YEARS_X 	(SLIM_TIME_DAYS_4YEARS * 25)
#define SLIM_TIME_DAYS_400YEARS		(SLIM_TIME_DAYS_100YEARS * 3 + SLIM_TIME_DAYS_100YEARS_X)
#define SLIM_TIME_DAYS_1971_2000	(365 + SLIM_TIME_DAYS_4YEARS * 7 + 365)

enum {
	SLIM_TIME_WORDTYPE_WEEKDAY,
	SLIM_TIME_WORDTYPE_MONTH,
	SLIM_TIME_WORDTYPE_TZAREA,
	SLIM_TIME_WORDTYPE_AMPM,
	SLIM_TIME_WORDTYPE_BCAD,
	SLIM_TIME_WORDTYPES
}; /* constants for slim_time_word_effect.type */

/* type */

struct slim_time_word_effect_ {
	slim_int type;
	slim_int value;
};
typedef struct slim_time_word_effect_ slim_time_word_effect;

/* variable */

SLIM_PRIVATE SLIM_ROM slim_int cSlim_TimeBeginDaysOfMonth[2][12] = {
	{0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
	{0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335}
};

/* Note: This table depends on SLIM_TKID_TIMEF_xxx. */
SLIM_PRIVATE SLIM_ROM slim_time_word_effect cSlim_TimeWordEffect[] = {
	{/* SUNDAY */		SLIM_TIME_WORDTYPE_WEEKDAY,	0},
	{/* MONDAY */		SLIM_TIME_WORDTYPE_WEEKDAY,	1},
	{/* TUESDAY */		SLIM_TIME_WORDTYPE_WEEKDAY,	2},
	{/* WEDNESDAY */	SLIM_TIME_WORDTYPE_WEEKDAY,	3},
	{/* THURSDAY */		SLIM_TIME_WORDTYPE_WEEKDAY,	4},
	{/* FRIDAY */		SLIM_TIME_WORDTYPE_WEEKDAY,	5},
	{/* SATURDAY */		SLIM_TIME_WORDTYPE_WEEKDAY,	6},

	/*  If it is not this order, compatibility with IE and Mozilla is miss
		when it is used from JavaScript. */
	{/* DECEMBER */		SLIM_TIME_WORDTYPE_MONTH,	11},
	{/* NOVEMBER */		SLIM_TIME_WORDTYPE_MONTH,	10},
	{/* OCTOBER */		SLIM_TIME_WORDTYPE_MONTH,	9},
	{/* SEPTEMBER */	SLIM_TIME_WORDTYPE_MONTH,	8},
	{/* AUGUST */		SLIM_TIME_WORDTYPE_MONTH,	7},
	{/* JULY */			SLIM_TIME_WORDTYPE_MONTH,	6},
	{/* JUNE */			SLIM_TIME_WORDTYPE_MONTH,	5},
	{/* MAY */			SLIM_TIME_WORDTYPE_MONTH,	4},
	{/* APRIL */		SLIM_TIME_WORDTYPE_MONTH,	3},
	{/* MARCH */		SLIM_TIME_WORDTYPE_MONTH,	2},
	{/* FEBRUARY */		SLIM_TIME_WORDTYPE_MONTH,	1},
	{/* JANUARY */		SLIM_TIME_WORDTYPE_MONTH,	0},

	{/* GMT */		SLIM_TIME_WORDTYPE_TZAREA,	0 * SLIM_TIME_MINS_PER_HOUR},	/* Greenwich Mean Time */
	{/* UT */		SLIM_TIME_WORDTYPE_TZAREA,	0 * SLIM_TIME_MINS_PER_HOUR},	/* Universal Time */
	{/* UTC */		SLIM_TIME_WORDTYPE_TZAREA,	0 * SLIM_TIME_MINS_PER_HOUR},	/* Universal Coordinate Time */
	{/* EST */		SLIM_TIME_WORDTYPE_TZAREA,	5 * SLIM_TIME_MINS_PER_HOUR},	/* US Eastern Standard Time */
	{/* EDT */		SLIM_TIME_WORDTYPE_TZAREA,	4 * SLIM_TIME_MINS_PER_HOUR},	/* US Eastern Daylight Saving Time */
	{/* CST */		SLIM_TIME_WORDTYPE_TZAREA,	6 * SLIM_TIME_MINS_PER_HOUR},	/* US Central Standard Time */
	{/* CDT */		SLIM_TIME_WORDTYPE_TZAREA,	5 * SLIM_TIME_MINS_PER_HOUR},	/* US Central Daylight Saving Time */
	{/* MST */		SLIM_TIME_WORDTYPE_TZAREA,	7 * SLIM_TIME_MINS_PER_HOUR},	/* US Mountain Standard Time */
	{/* MDT */		SLIM_TIME_WORDTYPE_TZAREA,	6 * SLIM_TIME_MINS_PER_HOUR},	/* US Mountain Daylight Saving Time */
	{/* PST */		SLIM_TIME_WORDTYPE_TZAREA,	8 * SLIM_TIME_MINS_PER_HOUR},	/* US Pacific Standard Time */
	{/* PDT */		SLIM_TIME_WORDTYPE_TZAREA,	7 * SLIM_TIME_MINS_PER_HOUR},	/* US Pacific Daylight Saving Time */
	{/* JST */		SLIM_TIME_WORDTYPE_TZAREA,	-9 * SLIM_TIME_MINS_PER_HOUR},	/* Japan Standard Time */
#if 0
	/*
		Caution :
		The abbreviation of Standard and Daylight Saving Time of Eastern Australia are
		conflicted with it of US Eastern. 
		The heads two characters of the abbreviation of Standard and Daylight Saving Time
		of Western Europe are the same as Wednesday. But, it won't be a fatal problem,
		because a week-day is ignored and the time-zone offset of WET is 0.
	*/
	{/* AKST */		SLIM_TIME_WORDTYPE_TZAREA,	9 * SLIM_TIME_MINS_PER_HOUR},	/* Alaska Standard Time */
	{/* YST */		SLIM_TIME_WORDTYPE_TZAREA,	9 * SLIM_TIME_MINS_PER_HOUR},	/* Alaska Standard Time */
	{/* AKDT */		SLIM_TIME_WORDTYPE_TZAREA,	8 * SLIM_TIME_MINS_PER_HOUR},	/* Alaska Daylight Saving Time */
	{/* YDT */		SLIM_TIME_WORDTYPE_TZAREA,	8 * SLIM_TIME_MINS_PER_HOUR},	/* Alaska Daylight Saving Time */
	{/* AST */		SLIM_TIME_WORDTYPE_TZAREA,	4 * SLIM_TIME_MINS_PER_HOUR},	/* Atlantic Standard Time */
	{/* ADT */		SLIM_TIME_WORDTYPE_TZAREA,	3 * SLIM_TIME_MINS_PER_HOUR},	/* Atlantic Daylight Saving Time */
	{/* NST */		SLIM_TIME_WORDTYPE_TZAREA,	3 * SLIM_TIME_MINS_PER_HOUR + 30},/* Newfoundland Standard Time */
	{/* NDT */		SLIM_TIME_WORDTYPE_TZAREA,	2 * SLIM_TIME_MINS_PER_HOUR + 30},/* Newfoundland Daylight Saving Time */
	{/* WET */		SLIM_TIME_WORDTYPE_TZAREA,	0 * SLIM_TIME_MINS_PER_HOUR},	/* Western Europe Standard Time */
	{/* WETDST */	SLIM_TIME_WORDTYPE_TZAREA,	-1 * SLIM_TIME_MINS_PER_HOUR},	/* Western Europe Daylight Saving Time */
	{/* BST */		SLIM_TIME_WORDTYPE_TZAREA,	-1 * SLIM_TIME_MINS_PER_HOUR},	/* Western Europe Daylight Saving Time */
	{/* MET */		SLIM_TIME_WORDTYPE_TZAREA,	-1 * SLIM_TIME_MINS_PER_HOUR},	/* Middle/Central Europe Standard Time */
	{/* CET */		SLIM_TIME_WORDTYPE_TZAREA,	-1 * SLIM_TIME_MINS_PER_HOUR},	/* Middle/Central Europe Standard Time */
	{/* MEZ */		SLIM_TIME_WORDTYPE_TZAREA,	-1 * SLIM_TIME_MINS_PER_HOUR},	/* Middle/Central Europe Standard Time */
	{/* METDST */	SLIM_TIME_WORDTYPE_TZAREA,	-2 * SLIM_TIME_MINS_PER_HOUR},	/* Middle Europe Daylight Saving Time */
	{/* MESZ */		SLIM_TIME_WORDTYPE_TZAREA,	-2 * SLIM_TIME_MINS_PER_HOUR},	/* Middle Europe Daylight Saving Time */
	{/* EET */		SLIM_TIME_WORDTYPE_TZAREA,	-2 * SLIM_TIME_MINS_PER_HOUR},	/* Eastern Europe Standard Time */
	{/* EETDST */	SLIM_TIME_WORDTYPE_TZAREA,	-3 * SLIM_TIME_MINS_PER_HOUR},	/* Eastern Europe Daylight Saving Time */
	{/* WST */		SLIM_TIME_WORDTYPE_TZAREA,	-8 * SLIM_TIME_MINS_PER_HOUR},	/* Western Australia Standard Time */
	{/* EST */		SLIM_TIME_WORDTYPE_TZAREA,	-10 * SLIM_TIME_MINS_PER_HOUR},	/* Eastern Australia Standard Time */
	{/* EDT */		SLIM_TIME_WORDTYPE_TZAREA,	-11 * SLIM_TIME_MINS_PER_HOUR},	/* Eastern Australia Daylight Saving Time */
	{/* NZST */		SLIM_TIME_WORDTYPE_TZAREA,	-12 * SLIM_TIME_MINS_PER_HOUR},	/* New Zealand Standard Time */
	{/* NZDT */		SLIM_TIME_WORDTYPE_TZAREA,	-13 * SLIM_TIME_MINS_PER_HOUR},	/* New Zealand Daylight Saving Time */
#endif

	{/* AM */	SLIM_TIME_WORDTYPE_AMPM,	0},
	{/* A.M. */	SLIM_TIME_WORDTYPE_AMPM,	0},
	{/* PM */	SLIM_TIME_WORDTYPE_AMPM,	1},
	{/* P.M. */	SLIM_TIME_WORDTYPE_AMPM,	1},

	{/* BC */	SLIM_TIME_WORDTYPE_BCAD,	0},
	{/* B.C. */	SLIM_TIME_WORDTYPE_BCAD,	0},
	{/* AD */	SLIM_TIME_WORDTYPE_BCAD,	1},
	{/* A.D. */	SLIM_TIME_WORDTYPE_BCAD,	1},
};

/* fucntion */

static slim_int
slim_time_days_from_year(slim_int in_year)
{
	slim_int n;

	SLIM_ENTER(slim_time_days_from_year);

	in_year -= 2000;
	n = 365 * in_year;
	if (in_year >= 1) {
		in_year--;
		n += in_year / 4 - in_year / 100 + in_year / 400 + 1;
	} else {
		in_year = -in_year;
		n -= in_year / 4 - in_year / 100 + in_year / 400;
	}
	return n + SLIM_TIME_DAYS_1971_2000;
}

static slim_int
slim_time_4years_from_days(slim_int in_days)
{
	SLIM_ENTER(slim_time_4years_from_days);

	in_days -= 366;
	if (in_days < 0) {
		return 0;
	} else {
		return in_days / 365 + 1;
	}
}

static slim_int
slim_time_400years_from_days(slim_int in_days)
{
	slim_int a, b, c, d;

	SLIM_ENTER(slim_time_400years_from_days);

	a = in_days - SLIM_TIME_DAYS_100YEARS_X;
	if (a < 0) {
		return in_days / SLIM_TIME_DAYS_4YEARS * 4
				+ slim_time_4years_from_days(in_days % SLIM_TIME_DAYS_4YEARS);
	} else {
		b = a % SLIM_TIME_DAYS_100YEARS;
		c = b - SLIM_TIME_DAYS_4YEARS_X;
		if (c < 0) {
			d = b / 365;
		} else {
			d = (c / SLIM_TIME_DAYS_4YEARS + 1) * 4
					+ slim_time_4years_from_days(c % SLIM_TIME_DAYS_4YEARS);
		}
		return (a / SLIM_TIME_DAYS_100YEARS + 1) * 100 + d;
	}
}

static slim_int
slim_time_year_from_days(slim_int in_days)
{
	slim_int n;

	SLIM_ENTER(slim_time_year_from_days);

	in_days -= SLIM_TIME_DAYS_1971_2000;
	if (in_days >= 0) {
		return 2000 + in_days / SLIM_TIME_DAYS_400YEARS * 400
				+ slim_time_400years_from_days(in_days % SLIM_TIME_DAYS_400YEARS);
	} else {
		n = (-1 - in_days) / SLIM_TIME_DAYS_400YEARS + 1;
		return 2000 - n * 400
				+ slim_time_400years_from_days(in_days + n * SLIM_TIME_DAYS_400YEARS);
	}
}

slim_int
slim_time_in_leap_year(slim_int in_year)
{
	SLIM_ENTER(slim_time_in_leap_year);

	/*	Only the existence of the rest is judged.
		So it doesn't need to mind the sign of in_year. */
	return (in_year % 4 != 0) || ((in_year % 100 == 0) && (in_year % 400 != 0)) ? 0 : 1;
}

static void
slim_time_adjust_time(slim_time *inout_time)
{
	slim_int n, msecs;

	SLIM_ENTER(slim_time_adjust_time);

	msecs = inout_time->msec;

	if (msecs >= SLIM_TIME_MSECS_PER_DAY) {
		n = msecs / SLIM_TIME_MSECS_PER_DAY;
	} else if (msecs < 0) {
		n = -((-1 - msecs) / SLIM_TIME_MSECS_PER_DAY + 1);
	} else {
		return;
	}
	inout_time->day += n;
	inout_time->msec -= n * SLIM_TIME_MSECS_PER_DAY;
}

static void
slim_time_output_char(slim_char in_c, slim_int *inout_rest, slim_char **out_s)
{
	SLIM_ENTER(slim_time_output_char);

	/* When the out_s is slim_nil, it does not actually output anything. */

	if (*out_s && *inout_rest > 0) {
		*(*out_s)++ = in_c;
	}
	(*inout_rest)--;
}

static void
slim_time_output_str(slim_char *in_s, slim_int in_maxsize, slim_int *inout_rest,
		slim_char **out_s)
{
	/*	Caution : Don't write in the out_s directly. Use slim_time_output_char(). */

	SLIM_ENTER(slim_time_output_str);

	/* When the in_maxszie is negative, it means that there is no limitation. */

	while (*in_s != SLIM_C('\0') && in_maxsize != 0) {
		slim_time_output_char(*in_s++, inout_rest, out_s);
		if (in_maxsize > 0) {
			in_maxsize--;
		}
	}
}

static void
slim_time_output_num(slim_int in_n, slim_int in_digit, slim_bool in_zerosuppress,
		slim_int *inout_rest, slim_char **out_s)
{
	/*	Caution : Don't write in the out_s directly. Use slim_time_output_char(). */

	slim_char buf[10]; /* the longest is "2147483647" */
	slim_char *p;
	slim_int n, digit;

	SLIM_ENTER(slim_time_output_num);

	/* When the in_digit is negative, it means that there is no limitation. */

	if (in_n < 0) {
		in_n = -in_n;
		slim_time_output_char(SLIM_C('-'), inout_rest, out_s);
	}
	p = &buf[10];
	do {
		n = in_n / 10;
		*--p = (slim_char)(in_n - n * 10 + SLIM_C('0'));
		in_n = n;
	} while (in_n != 0);
	digit = &buf[10] - p;
	if (in_digit >= 0 && in_digit < digit) {
		p += digit - in_digit;
		digit = in_digit;
	} else if (!in_zerosuppress && in_digit > digit) {
		while (in_digit > digit) {
			slim_time_output_char(SLIM_C('0'), inout_rest, out_s);
			in_digit--;
		}
 	}
	while (digit > 0) {
		slim_time_output_char(*p++, inout_rest, out_s);
		digit--;
	}
}

/* API */

/*
	The specification of slim_time_tzoffset().

	* The return value is the difference in time based on UTC. A unit is minute.
	  e.g. -(9 * 60) in Japan.
*/
slim_int
slim_time_tzoffset(void)
{
	SLIM_ENTER(slim_time_tzoffset);

	return slimGetTZOffsetPeer();
}

/*
	The specification of slim_time_utcdate().

	* The in_time is based on UTC. The out_date is based on UTC, too.
*/
SLIM_API void
slim_time_utcdate(slim_time *in_time, slim_date *out_date)
{
	slim_int year, mon, ydays, wday, leap, msecs;

	SLIM_ENTER(slim_time_utcdate);

	year = slim_time_year_from_days(in_time->day);
	out_date->year = year;

	ydays = in_time->day - slim_time_days_from_year(year);
	out_date->yday = ydays;

	leap = slim_time_in_leap_year(year);

	mon = ydays / 31;
	if (ydays >= cSlim_TimeBeginDaysOfMonth[leap][mon + 1] && mon != 11) {
		mon++;
	}
	out_date->mon = mon;

	out_date->mday = ydays - cSlim_TimeBeginDaysOfMonth[leap][mon] + 1;

	wday = (in_time->day + 4) % 7;
	if (wday < 0) {
		wday += 7;
	}
	out_date->wday = wday;

	/* in_time->msec is absolutely positive */
	SLIM_ASSERT(in_time->msec >= 0 && in_time->msec < SLIM_TIME_MSECS_PER_DAY);
	msecs = in_time->msec;
	out_date->hour = msecs / SLIM_TIME_MSECS_PER_HOUR;
	msecs -= out_date->hour * SLIM_TIME_MSECS_PER_HOUR;
	out_date->min = msecs / SLIM_TIME_MSECS_PER_MIN;
	msecs -= out_date->min * SLIM_TIME_MSECS_PER_MIN;
	out_date->sec = msecs / SLIM_TIME_MSECS_PER_SEC;
	out_date->msec = msecs - out_date->sec * SLIM_TIME_MSECS_PER_SEC;
}

/*
	The specification of slim_time_regiondate().

	* The in_time is based on UTC. The out_date is based on region.
*/
SLIM_API void
slim_time_regiondate(slim_time *in_time, slim_date *out_date)
{
	slim_time t;

	SLIM_ENTER(slim_time_regiondate);

	t = *in_time;

	/* Ugh!: Daylight-Saving is ignored. */
	t.msec -= slim_time_tzoffset() * SLIM_TIME_MSECS_PER_MIN;
	slim_time_adjust_time(&t);

	slim_time_utcdate(&t, out_date);
}

/*
	The specification of slim_time_utctime().

	* The in_date is based on UTC. The out_time is based on UTC, too.

	* The wday and yday members of the in_date are ignored.

	* The other members of the in_date are permit to have unnormalized values outside of
	  their normal ranges.

	* The members of the in_date are not corrected like mktime().
*/
SLIM_API void
slim_time_utctime(slim_date *in_date, slim_time *out_time)
{
	slim_int year, mon, day, msec, a, b;

	SLIM_ENTER(slim_time_utctime);

	mon = in_date->mon;
	if (mon >= 12) {
		year = mon / 12;
		mon -= year * 12;
	} else if (mon < 0) {
		year = -((-1 - mon) / 12 + 1);
		mon -= year * 12;
	} else {
		year = 0;
	}
	year += in_date->year;
	day = slim_time_days_from_year(year)
			+ cSlim_TimeBeginDaysOfMonth[slim_time_in_leap_year(year)][mon]
			+ in_date->mday - 1;

	a = in_date->hour;
	if (a >= SLIM_TIME_HOURS_PER_DAY) {
		b = a / SLIM_TIME_HOURS_PER_DAY;
		msec = (a - b * SLIM_TIME_HOURS_PER_DAY) * SLIM_TIME_MSECS_PER_HOUR;
	} else if (a < 0) {
		b = -((-1 - a) / SLIM_TIME_HOURS_PER_DAY + 1);
		msec = (a - b * SLIM_TIME_HOURS_PER_DAY) * SLIM_TIME_MSECS_PER_HOUR;
	} else {
		b = 0;
		msec = a * SLIM_TIME_MSECS_PER_HOUR;
	}
	day += b;

	a = in_date->min;
	if (a >= SLIM_TIME_MINS_PER_DAY) {
		b = a / SLIM_TIME_MINS_PER_DAY;
		msec += (a - b * SLIM_TIME_MINS_PER_DAY) * SLIM_TIME_MSECS_PER_MIN;
	} else if (a < 0) {
		b = -((-1 - a) / SLIM_TIME_MINS_PER_DAY + 1);
		msec += (a - b * SLIM_TIME_MINS_PER_DAY) * SLIM_TIME_MSECS_PER_MIN;
	} else {
		b = 0;
		msec += a * SLIM_TIME_MSECS_PER_MIN;
	}
	day += b;

	a = in_date->sec;
	if (a >= SLIM_TIME_SECS_PER_DAY) {
		b = a / SLIM_TIME_SECS_PER_DAY;
		msec += (a - b * SLIM_TIME_SECS_PER_DAY) * SLIM_TIME_MSECS_PER_SEC;
	} else if (a < 0) {
		b = -((-1 - a) / SLIM_TIME_SECS_PER_DAY + 1);
		msec += (a - b * SLIM_TIME_SECS_PER_DAY) * SLIM_TIME_MSECS_PER_SEC;
	} else {
		b = 0;
		msec += a * SLIM_TIME_MSECS_PER_SEC;
	}
	day += b;

	a = in_date->msec;
	if (a >= SLIM_TIME_MSECS_PER_DAY) {
		b = a / SLIM_TIME_MSECS_PER_DAY;
		msec += (a - b * SLIM_TIME_MSECS_PER_DAY);
	} else if (a < 0) {
		b = -((-1 - a) / SLIM_TIME_MSECS_PER_DAY + 1);
		msec += (a - b * SLIM_TIME_MSECS_PER_DAY);
	} else {
		b = 0;
		msec += a;
	}
	day += b;

	if (msec >= SLIM_TIME_MSECS_PER_DAY) {
		b = msec / SLIM_TIME_MSECS_PER_DAY;
		msec -= b * SLIM_TIME_MSECS_PER_DAY;
		day += b;
	}
	out_time->day = day;
	out_time->msec = msec;
}

/*
	The specification of slim_time_regiontime().

	* The in_date is based on region. The out_time is based on UTC.

	* The Others are the same as slim_time_utctime().
*/
SLIM_API void
slim_time_regiontime(slim_date *in_date, slim_time *out_time)
{
	SLIM_ENTER(slim_time_regiontime);

	slim_time_utctime(in_date, out_time);

	/* Ugh!: Daylight-Saving is ignored. */
	out_time->msec += slim_time_tzoffset() * SLIM_TIME_MSECS_PER_MIN;
	slim_time_adjust_time(out_time);
}

/*
	The specification of slim_time_offset_sec().

	* The out_time is based on UTC.

*/
void
slim_time_offset_sec(slim_time *out_time, slim_int in_sec)
{
	SLIM_ENTER(slim_time_offset_sec);

	if (in_sec > 0) {
		out_time->day += in_sec / SLIM_TIME_SECS_PER_DAY;
		out_time->msec += (in_sec % SLIM_TIME_SECS_PER_DAY) * 1000;
	} else {
		in_sec = -in_sec;
		out_time->day -= in_sec / SLIM_TIME_SECS_PER_DAY;
		out_time->msec -= (in_sec % SLIM_TIME_SECS_PER_DAY) * 1000;
	}
	slim_time_adjust_time(out_time);
}

/*
	The specification of slim_time_currenttime().

	* The out_time is based on UTC.

*/
slim_bool
slim_time_currenttime(slim_time *out_time)
{
	slim_date date;

	SLIM_ENTER(slim_time_currenttime);

	if (slimGetCurrentDatePeer(&date.year, &date.mon, &date.mday, &date.hour,
			&date.min, &date.sec, &date.msec) != SLIM_E_OK) {
		out_time->day = out_time->msec = 0;
		return slim_false;
	} else {
		slim_time_regiontime(&date, out_time);
		return slim_true;
	}
}
#ifdef SLIM_CONFIG_USE_GEOLOCATION
/* TODO: memory check*/
slim_bool
slim_time_msectime(slim_word *out_time)
{
	slim_time* time = slim_nil;
    SLIM_ENTER(slim_time_msectime);
	time = (slim_time*)slim_memory_zeroalloc(sizeof(slim_time));

	if(time)
	{
		slim_time_currenttime(time);
		*out_time = time->day;
		*out_time *= SLIM_TIME_MSECS_PER_DAY;
		*out_time += time->msec;
		slim_memory_free(time);
		return slim_true;
	}
	slim_memory_free(time);
	out_time = slim_nil;
	return slim_false;
}
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
/*
	The specification of slim_time_cmp().

	* This function compares in_t2 with in_t1. If it corresponds to the condition of
	  in_mode, slim_true is returned. Otherwise, slim_false is returned.

	* The following function is provided as a macro.
		slim_bool slim_time_cmp_less_than(slim_time *t1, slim_time *t2)
		slim_bool slim_time_cmp_greater_than(slim_time *t1, slim_time *t2)
		slim_bool slim_time_cmp_less_than_equal(slim_time *t1, slim_time *t2)
		slim_bool slim_time_cmp_greater_than_equal(slim_time *t1, slim_time *t2)
		slim_bool slim_time_cmp_equal(slim_time *t1, slim_time *t2)
		slim_bool slim_time_cmp_not_equal(slim_time *t1, slim_time *t2)
*/
slim_bool
slim_time_cmp(slim_time *in_t1, slim_time *in_t2, slim_int in_mode)
{
	slim_int k; /* -1 means t1 < t2. 0 means t1 == t2. 1 means t1 > t2. */

	SLIM_ENTER(slim_time_cmp);

	if (in_t1->day < in_t2->day) {
		k = -1;
	} else if (in_t1->day > in_t2->day) {
		k = 1;
	} else {
		if (in_t1->msec < in_t2->msec) {
			k = -1;
		} else if (in_t1->msec > in_t2->msec) {
			k = 1;
		} else {
			k = 0;
		}
	}

	switch (in_mode) {
	case SLIM_TIME_CMP_LESS_THAN: /* < */
		return k == -1 ? slim_true : slim_false;
	case SLIM_TIME_CMP_GREATER_THAN: /* > */
		return k == 1 ? slim_true : slim_false;
	case SLIM_TIME_CMP_LESS_THAN_EQUAL: /* <= */
		return k == -1 || k == 0 ? slim_true : slim_false;
	case SLIM_TIME_CMP_GREATER_THAN_EQUAL: /* >= */
		return k == 1 || k == 0 ? slim_true : slim_false;
	case SLIM_TIME_CMP_EQUAL: /* == */
		return k == 0 ? slim_true : slim_false;
	case SLIM_TIME_CMP_NOT_EQUAL: /* != */
		return k != 0 ? slim_true : slim_false;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

/*
	The specification of slim_time_parse().

	* If in_s is injustice, out_time is ineffective, and slim_false is returned.
	  If in_s is justice, out_time is effective, and slim_true is returned.

	* The following date formats can be interpreted.

		17-Feb-94 10:03:55		--- rfc850 old HTTP format
		94/2/17 10:03:55		--- ??? (Year should be beyond 70.)
		94/Feb/17 10:03:55		--- ??? (Year should be beyond 70.)
		2/17/94 10:03:55		--- ???
		Feb/17/94 10:03:55		--- ???
		94 Feb 17 10:03:55		--- ??? (Year should be beyond 70.)
		Feb 17 10:03:55 1994	--- ctime, asctime format
		17 Feb 1994 10:03:55	--- rfc1123 HTTP format
		19940217T100355			--- ISO8601 compact format
		1994-02-17T10:03:55		--- ISO8601 format compatible with W3C DTF and rfc3339
		1994-02-17 10:03:55		--- another rfc3339 format
		1994-Feb-17 10:03:55	--- ???
		94 Feb 10:03:55 17		--- broken ??? (Year should be beyond 70.)
		94 10:03:55 Feb 17		--- broken ??? (Year should be beyond 70.)
		10:03:55 94 Feb 17		--- broken ??? (Year should be beyond 70.)
		Feb 17 1994 10:03:55	--- broken ctime, asctime format
		Feb 10:03:55 17 1994	--- broken ctime, asctime format
		10:03:55 Feb 17 1994	--- broken ctime, asctime format
		17 Feb 10:03:55 1994	--- broken rfc1123 HTTP format
		17 10:03:55 Feb 1994	--- broken rfc1123 HTTP format
		10:03:55 17 Feb 1994	--- broken rfc1123 HTTP format


	* The following date formats and more are mistaken, or can't be interpreted.

		2-17-1994 10:03:55		--- ???
		Feb-17-1994 10:03:55	--- ???
		17-2-1994 10:03:55		--- ???
		17/2/1994 10:03:55		--- ???
		17/Feb/1994 10:03:55	--- common logfile format
		1994 2 17  10:03:55		--- ???
		2 17 1994 10:03:55		--- ???
		17 2 1994 10:03:55		--- ???

	* The inside of () is recognized with all the formats as a comment.
	  The nest of comment is permitted, too.

	* white-space and comma are recognized as a delimited character with all the formats.

	* When year is under 100, year is corrected with all the formats.
	  The way of correcting it is specified in the 3rd argument.

		SLIM_TIME_YEAR_CORRECT_STATIC : added 1900 simply(the same as JavaScript).

		SLIM_TIME_YEAR_CORRECT_DYNAMIC : corrected within 80 before and 19 after
										 the current year(the same as Java).

	* The following time-zone offset can be recognized with all the formats.

		+hhmm  +hh  +hh:mm  -hhmm  -hh  -hh:mm

	* All hour, minute and second can be omitted with all the formats.
	  Or, only second can be omitted with all the formats.
	  In the case of them, an omitted thing is handled as 0.

	* When more than two characters match(no case sensitive), a word is recognized
	  with all the formats. Ju is evaluated as July, not June.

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
slim_bool
slim_time_parse(slim_char *in_s, slim_int in_len, slim_int in_flag, slim_time *out_time)
{
	slim_int pos, n, nest, start, i, j, len, periods, digits;
	slim_char cur_c, prev_c, *name;
	slim_int tz_offset, tz_area;
	slim_bool found_tz_offset, found_tz_area;
	slim_bool next_not_year, next_not_sec, next_not_tz_offset, next_tz_offset_min, next_frac;
	slim_int am_pm, bc_ad;
	slim_int year, mon, mday, hour, min, sec, msec;
	slim_date date;

	SLIM_ENTER(slim_time_parse);

	SLIM_INT_UNINITIALIZE(tz_offset);
	SLIM_INT_UNINITIALIZE(tz_area);

	pos = 0;

	prev_c = SLIM_C(' ');

	found_tz_offset = slim_false;
	found_tz_area = slim_false;

	next_not_year = slim_false;
	next_not_sec = slim_false;
	next_not_tz_offset = slim_false;
	next_tz_offset_min = slim_false;
	next_frac = slim_false;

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
		if (cur_c <= SLIM_C(' ')) {
			continue;

		/* delimited characters */
		} else if (cur_c == SLIM_C(',') || cur_c == SLIM_C('+') || cur_c == SLIM_C('-') ||
				cur_c == SLIM_C(':') || cur_c == SLIM_C('/') || cur_c == SLIM_C('.')) {
			prev_c = cur_c;
			continue;

		/* comments */
		} else if (cur_c == SLIM_C('(')) {
			nest = 0;
			while (pos < in_len) {
				cur_c = in_s[pos++];
				if (cur_c == SLIM_C(')')) {
					if (--nest < 0) {
						break;
					}
				} else if (cur_c == SLIM_C('(')) {
					nest++;
				}
			}

		/* numbers */
		} else if (cur_c >= SLIM_C('0') && cur_c <= SLIM_C('9')) {
			n = digits = 0;
			for (;;) {
				digits++;
				if (!next_frac) {
					n = n * 10 + cur_c - SLIM_C('0');
				} else {
					switch (digits) {
					case 1:
						n += (cur_c - SLIM_C('0')) * 10000;
						break;
					case 2:
						n += (cur_c - SLIM_C('0')) * 1000;
						break;
					case 3:
						n += (cur_c - SLIM_C('0')) * 100;
						break;
					case 4:
						n += (cur_c - SLIM_C('0')) * 10;
						break;
					case 5:
						n += (cur_c - SLIM_C('0'));
						break;
					default:
						break;
					}
				}
				if (pos >= in_len)
					break;
				cur_c = in_s[pos];
				if (cur_c < SLIM_C('0') || cur_c > SLIM_C('9')) {
					break;
				}
				pos++;
			}
			while (pos < in_len) {
				cur_c = in_s[pos];
				if (cur_c > SLIM_C(' ')) {
					break;
				}
				pos++;
			}
			if (pos >= in_len || (cur_c != SLIM_C(':') && cur_c != SLIM_C(',') &&
					cur_c != SLIM_C('/') && cur_c != SLIM_C('-') && cur_c != SLIM_C('.') &&
					cur_c != SLIM_C('T') && cur_c != SLIM_C('t'))) {
				cur_c = SLIM_C(' ');
			}

			if ((prev_c == SLIM_C('+') || prev_c == SLIM_C('-')) && !next_not_tz_offset) {
				if (n < 24) { /* e.g. GMT-9 */
					tz_offset = n * SLIM_TIME_MINS_PER_HOUR;
				} else { /* e.g. GMT-0900 */
					tz_offset = (n / 100) * SLIM_TIME_MINS_PER_HOUR + n % 100;
				}
				if (prev_c == SLIM_C('+')) {
					tz_offset = -tz_offset;
				}
				found_tz_offset = slim_true;
				if (cur_c == SLIM_C(':')) { /* e.g. GMT-09:30 */
					next_tz_offset_min = slim_true;
					if (tz_offset == 0 && prev_c == SLIM_C('+')) {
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
				next_tz_offset_min = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
			} else if (next_frac) {
				if (next_not_sec) {
					n *= SLIM_TIME_SECS_PER_MIN;
					sec = n / 100000;
					msec = (n / 100) % 1000;
				} else {
					msec = n / 100;
				}
				next_frac = slim_false;
#endif
			} else if (year < 0 && (n >= 70 ||
				(mon >= 0 && mday >= 0 && !next_not_year && cur_c != SLIM_C(':')))) {
				if (digits >= 6 && (cur_c == SLIM_C('T') || cur_c == SLIM_C('t'))) {
					mday = n % 100;
					mon = ((n / 100) % 100) - 1;
					year = n / 10000;
				} else {
					year = n;
				}
				if (cur_c != '-' || mon >= 0 || mday >= 0)
					next_not_tz_offset = slim_false;
				else
					next_not_tz_offset = slim_true;
			} else if (prev_c == SLIM_C('-') && next_not_tz_offset) {
				if (mday >= 0)
					goto error_exit;
				if (mon < 0) {
					mon = n - 1;
				} else {
					mday = n;
				}
				if (cur_c != '-')
					next_not_tz_offset = slim_false;
			} else if (cur_c == SLIM_C(':')) {
				if (hour < 0) {
					next_not_year = slim_true;
					hour = n;
				} else if (min < 0) {
					next_not_year = slim_true;
					min = n;
				} else if (sec < 0) {
					next_not_year = slim_false;
					sec = n;
				} else {
					goto error_exit;
				}
			} else if (cur_c == SLIM_C('/')) {
				if (mon < 0) {
					mon = n - 1;
				} else if (mday < 0) {
					mday = n;
				} else {
					goto error_exit;
				}
			} else {
				if (year >= 0 && mon >= 0 && mday >= 0 && hour < 0 && min < 0 && sec < 0) {
					next_not_year = slim_false;
					switch (digits) {
					case 4:
						next_not_sec = slim_true;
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
					if (cur_c == SLIM_C('.'))
						next_frac = slim_true;
				} else if (hour >= 0 && min < 0) {
					next_not_year = slim_false;
					min = n;
					next_not_sec = slim_true;
					if (cur_c == SLIM_C('.'))
						next_frac = slim_true;
				} else if (hour >= 0 && min >= 0 && sec < 0 && !next_not_sec) {
					next_not_year = slim_false;
					sec = n;
					if (cur_c == SLIM_C('.'))
						next_frac = slim_true;
				} else {
					if (mday >= 0) {
						goto error_exit;
					}
					mday = n;
					if (mon < 0 && year < 0 && cur_c == SLIM_C('-')) {
						next_not_tz_offset = slim_true;
					}
				}
			}

		/* continued characters */
		} else {
			start = pos - 1;
			periods = 0;
			while (pos < in_len) {
				cur_c = in_s[pos];
				if (!((cur_c >= SLIM_C('a') && cur_c <= SLIM_C('z')) ||
						(cur_c >= SLIM_C('A') && cur_c <= SLIM_C('Z')) ||
						cur_c == SLIM_C('.'))) {
					break;
				}
				if (cur_c == SLIM_C('.')) {
					periods++;
				}
				pos++;
			}
			len = pos - start;
			/*	If more than two characters match, it is valid.
				But, periods aren't included. Because "A." is mistaken in "AM". */
			if (len >= 2 + periods) {
				for (i = 0; i < SLIM_TOKEN_TIMEF_ENUMS; i++) {
					name = TimeEffectInfo_GetItemName(i);
					for (j = 0; j < len; j++) {
						cur_c = in_s[start + j];
						if (cur_c >= SLIM_C('a') && cur_c <= SLIM_C('z')) {
							cur_c -= SLIM_C('a') - SLIM_C('A');
						}
						if (cur_c != name[j]) {
							break;
						}
					}
					if (j == len) {
						break;
					}
 				}
				if (i == SLIM_TOKEN_TIMEF_ENUMS) {
					goto error_exit;
				}
				switch (cSlim_TimeWordEffect[i].type) {
				case SLIM_TIME_WORDTYPE_AMPM:
					am_pm = cSlim_TimeWordEffect[i].value;
					break;
				case SLIM_TIME_WORDTYPE_WEEKDAY:
					/* do nothing */
					break;
				case SLIM_TIME_WORDTYPE_MONTH:
					if (mon >= 0) {
						goto error_exit;
					}
					mon = cSlim_TimeWordEffect[i].value;
					break;
				case SLIM_TIME_WORDTYPE_TZAREA:
					tz_area = cSlim_TimeWordEffect[i].value;
					found_tz_area = slim_true;
					break;
				case SLIM_TIME_WORDTYPE_BCAD:
					bc_ad = cSlim_TimeWordEffect[i].value;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
			} else if (periods == 0 && len == 1) {
				if ((in_s[start] == SLIM_C('T') || in_s[start] == SLIM_C('t'))
					&& year >= 0 && mon >= 0 && mday >= 0) {
					/* do nothing */
				} else if ((in_s[start] == SLIM_C('Z') || in_s[start] == SLIM_C('z'))
					&& hour >= 0 && min >= 0) {
					tz_offset = 0;
					found_tz_offset = slim_true;
				} else {
					goto error_exit;
				}
			} else {
				goto error_exit;
			}
		}

		prev_c = SLIM_C(' ');
	}

	/* year, month and month-day can't be omitted. */
	if (year < 0 || mon < 0 || mday < 0) {
		goto error_exit;
	}

	/*	All hour, minute and second can be omitted.
		Or, only second can be omitted.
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
		if (am_pm == 1) { /* PM */
			/* 12:00 PM and 0:00 PM are evaluated as midday. */
			if (hour != 12) {
				hour += 12;
			}
		} else { /* AM */
			SLIM_ASSERT(am_pm == 0);
			/* 12:00 AM and 0:00 AM are evaluated as midnight. */
			if (hour == 12) {
				hour = 0;
			}
		}
	}

	if (bc_ad == -1) {
		if (year < 100) {
			if (in_flag & SLIM_TIME_YEAR_CORRECT_STATIC) {
				/* added 1900 simply(the same as JavaScript). */
				year += 1900;
			} else {
				SLIM_ASSERT(in_flag & SLIM_TIME_YEAR_CORRECT_DYNAMIC);
				if (slimGetCurrentDatePeer(&date.year, &date.mon, &date.mday,
						&date.hour, &date.min, &date.sec, &date.msec) == SLIM_E_OK) {
					/*	corrected within 80 before and 19 after the current
						year(the same as Java). */
					SLIM_ASSERT(date.year >= 100);
					year += date.year - (date.year % 100);
					if (year < date.year - 80) {
						year += 100;
					} else if (year > date.year + 19) {
						year -= 100;
					}
				} else {
					/*	Ugh!: Nothing can be done. Under 90 is corrected the 2000's.
						Beyond 90 is corrected the 1900's. */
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
		SLIM_ASSERT(bc_ad == 1);
		/* do nothing */
	}

	if (found_tz_offset) {
		min += tz_offset;
	} else {
		/*	time-zone area is ignored when there is time-zone offset.
			e.g. EST-0100 is evaluated as GMT-0100.	*/
 		if (found_tz_area) {
			min += tz_area;
		}
	}

	date.year = year;
	date.mon = mon;
	date.mday = mday;
	date.hour = hour;
	date.min = min;
	date.sec = sec;
	date.msec = msec;

	if (found_tz_offset || found_tz_area || (in_flag & SLIM_TIME_TMZ_CORRECT_GMT)) {
		slim_time_utctime(&date, out_time);
	} else {
		/*	When it has neither time-zone offset nor time-zone area,
			it is handled as region time. */
		slim_time_regiontime(&date, out_time);
	}

	return slim_true;

error_exit:
	return slim_false;
}

/*
	The specification of slim_time_parse_fill_omission().

	* If in_s is injustice, out_time is ineffective, and SLIM_TIME_WRONG_FORMAT is returned.
	  If in_s is omited, out_time is effective, and   SLIM_TIME_FILL_OMISSION
	  If in_s is justice, out_time is effective, and SLIM_TIME_OK is returned.

	* The following date formats can be interpreted.

		17-Feb-94 10:03:55		--- rfc850 old HTTP format
		94/2/17 10:03:55		--- ??? (Year should be beyond 70.)
		94/Feb/17 10:03:55		--- ??? (Year should be beyond 70.)
		2/17/94 10:03:55		--- ???
		Feb/17/94 10:03:55		--- ???
		94 Feb 17 10:03:55		--- ??? (Year should be beyond 70.)
		Feb 17 10:03:55 1994	--- ctime, asctime format
		17 Feb 1994 10:03:55	--- rfc1123 HTTP format
		19940217T100355			--- ISO8601 compact format
		1994-02-17T10:03:55		--- ISO8601 format compatible with W3C DTF and rfc3339
		1994-02-17 10:03:55		--- another rfc3339 format
		1994-Feb-17 10:03:55	--- ???
		94 Feb 10:03:55 17		--- broken ??? (Year should be beyond 70.)
		94 10:03:55 Feb 17		--- broken ??? (Year should be beyond 70.)
		10:03:55 94 Feb 17		--- broken ??? (Year should be beyond 70.)
		Feb 17 1994 10:03:55	--- broken ctime, asctime format
		Feb 10:03:55 17 1994	--- broken ctime, asctime format
		10:03:55 Feb 17 1994	--- broken ctime, asctime format
		17 Feb 10:03:55 1994	--- broken rfc1123 HTTP format
		17 10:03:55 Feb 1994	--- broken rfc1123 HTTP format
		10:03:55 17 Feb 1994	--- broken rfc1123 HTTP format
		10:03:55				--- fill date.
		17 Feb 1994			--- fill time.

	* The following date formats and more are mistaken, or can't be interpreted.

		2-17-1994 10:03:55		--- ???
		Feb-17-1994 10:03:55	--- ???
		17-2-1994 10:03:55		--- ???
		17/2/1994 10:03:55		--- ???
		17/Feb/1994 10:03:55	--- common logfile format
		1994 2 17  10:03:55		--- ???
		2 17 1994 10:03:55		--- ???
		17 2 1994 10:03:55		--- ???

	* The inside of () is recognized with all the formats as a comment.
	  The nest of comment is permitted, too.

	* white-space and comma are recognized as a delimited character with all the formats.

	* When year is under 100, year is corrected with all the formats.
	  The way of correcting it is specified in the 3rd argument.

		SLIM_TIME_YEAR_CORRECT_STATIC : added 1900 simply(the same as JavaScript).

		SLIM_TIME_YEAR_CORRECT_DYNAMIC : corrected within 80 before and 19 after
										 the current year(the same as Java).

	* The following time-zone offset can be recognized with all the formats.

		+hhmm  +hh  +hh:mm  -hhmm  -hh  -hh:mm

	* All hour, minute and second can be omitted with all the formats.
	  Or, only second can be omitted with all the formats.
	  In the case of them, an omitted thing is handled as 0.

	* When more than two characters match(no case sensitive), a word is recognized
	  with all the formats. Ju is evaluated as July, not June.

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
slim_bool
slim_time_parse_fill_omission(slim_char *in_s, slim_int in_len, slim_int in_flag, slim_time *out_time, slim_bool in_need_date)
{
	slim_int pos, n, nest, start, i, j, len, periods, digits;
	slim_char cur_c, prev_c, *name;
	slim_int tz_offset, tz_area;
	slim_bool found_tz_offset, found_tz_area;
	slim_bool next_not_year, next_not_sec, next_not_tz_offset, next_tz_offset_min, next_frac;
	slim_int am_pm, bc_ad;
	slim_int year, mon, mday, hour, min, sec, msec;
	slim_date date;
	slim_bool fill_omission;

	SLIM_ENTER(slim_time_parse);

	SLIM_INT_UNINITIALIZE(tz_offset);
	SLIM_INT_UNINITIALIZE(tz_area);

	if(in_len <= 0)
		goto error_exit;

	fill_omission = slim_false;
	pos = 0;

	prev_c = SLIM_C(' ');

	found_tz_offset = slim_false;
	found_tz_area = slim_false;

	next_not_year = slim_false;
	next_not_sec = slim_false;
	next_not_tz_offset = slim_false;
	next_tz_offset_min = slim_false;
	next_frac = slim_false;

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
		if (cur_c <= SLIM_C(' ')) {
			continue;

		/* delimited characters */
		} else if (cur_c == SLIM_C(',') || cur_c == SLIM_C('+') || cur_c == SLIM_C('-') ||
				cur_c == SLIM_C(':') || cur_c == SLIM_C('/') || cur_c == SLIM_C('.')) {
			prev_c = cur_c;
			continue;

		/* comments */
		} else if (cur_c == SLIM_C('(')) {
			nest = 0;
			while (pos < in_len) {
				cur_c = in_s[pos++];
				if (cur_c == SLIM_C(')')) {
					if (--nest < 0) {
						break;
					}
				} else if (cur_c == SLIM_C('(')) {
					nest++;
				}
			}

		/* numbers */
		} else if (cur_c >= SLIM_C('0') && cur_c <= SLIM_C('9')) {
			n = digits = 0;
			for (;;) {
				digits++;
				if (!next_frac) {
					n = n * 10 + cur_c - SLIM_C('0');
				} else {
					switch (digits) {
					case 1:
						n += (cur_c - SLIM_C('0')) * 10000;
						break;
					case 2:
						n += (cur_c - SLIM_C('0')) * 1000;
						break;
					case 3:
						n += (cur_c - SLIM_C('0')) * 100;
						break;
					case 4:
						n += (cur_c - SLIM_C('0')) * 10;
						break;
					case 5:
						n += (cur_c - SLIM_C('0'));
						break;
					default:
						break;
					}
				}
				if (pos >= in_len)
					break;
				cur_c = in_s[pos];
				if (cur_c < SLIM_C('0') || cur_c > SLIM_C('9')) {
					break;
				}
				pos++;
			}
			while (pos < in_len) {
				cur_c = in_s[pos];
				if (cur_c > SLIM_C(' ')) {
					break;
				}
				pos++;
			}
			if (pos >= in_len || (cur_c != SLIM_C(':') && cur_c != SLIM_C(',') &&
					cur_c != SLIM_C('/') && cur_c != SLIM_C('-') && cur_c != SLIM_C('.') &&
					cur_c != SLIM_C('T') && cur_c != SLIM_C('t'))) {
				cur_c = SLIM_C(' ');
			}

			if ((prev_c == SLIM_C('+') || prev_c == SLIM_C('-')) && !next_not_tz_offset) {
				if (n < 24) { /* e.g. GMT-9 */
					tz_offset = n * SLIM_TIME_MINS_PER_HOUR;
				} else { /* e.g. GMT-0900 */
					tz_offset = (n / 100) * SLIM_TIME_MINS_PER_HOUR + n % 100;
				}
				if (prev_c == SLIM_C('+')) {
					tz_offset = -tz_offset;
				}
				found_tz_offset = slim_true;
				if (cur_c == SLIM_C(':')) { /* e.g. GMT-09:30 */
					next_tz_offset_min = slim_true;
					if (tz_offset == 0 && prev_c == SLIM_C('+')) {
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
				next_tz_offset_min = slim_false;
			} else if (next_frac) {
				if (next_not_sec) {
					n *= SLIM_TIME_SECS_PER_MIN;
					sec = n / 100000;
					msec = (n / 100) % 1000;
				} else {
					msec = n / 100;
				}
				next_frac = slim_false;
			} else if (year < 0 && (n >= 70 ||
				(mon >= 0 && mday >= 0 && !next_not_year && cur_c != SLIM_C(':')))) {
				if (digits >= 6 && (cur_c == SLIM_C('T') || cur_c == SLIM_C('t'))) {
					mday = n % 100;
					mon = ((n / 100) % 100) - 1;
					year = n / 10000;
				} else {
					year = n;
				}
				if (cur_c != '-' || mon >= 0 || mday >= 0)
					next_not_tz_offset = slim_false;
				else
					next_not_tz_offset = slim_true;
			} else if (prev_c == SLIM_C('-') && next_not_tz_offset) {
				if (mday >= 0) {
					goto error_exit;
				}
				if (mon < 0) {
					mon = n - 1;
				} else {
					mday = n;
				}
				if (cur_c != '-')
					next_not_tz_offset = slim_false;
			} else if (cur_c == SLIM_C(':')) {
				if (hour < 0) {
					next_not_year = slim_true;
					hour = n;
				} else if (min < 0) {
					next_not_year = slim_true;
					min = n;
				} else if (sec < 0) {
					next_not_year = slim_false;
					sec = n;
				} else {
					goto error_exit;
				}
			} else if (cur_c == SLIM_C('/')) {
				if (mon < 0) {
					mon = n - 1;
				} else if (mday < 0) {
					mday = n;
				} else {
					goto error_exit;
				}
			} else {
				if (year >= 0 && mon >= 0 && mday >= 0 && hour < 0 && min < 0 && sec < 0) {
					next_not_year = slim_false;
					switch (digits) {
					case 4:
						next_not_sec = slim_true;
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
					if (cur_c == SLIM_C('.'))
						next_frac = slim_true;
				} else if (hour >= 0 && min < 0) {
					next_not_year = slim_false;
					min = n;
					next_not_sec = slim_true;
					if (cur_c == SLIM_C('.'))
						next_frac = slim_true;
				} else if (hour >= 0 && min >= 0 && sec < 0 && !next_not_sec) {
					next_not_year = slim_false;
					sec = n;
					if (cur_c == SLIM_C('.'))
						next_frac = slim_true;
				} else {
					if (mday >= 0 || sec >= 0) {	/* e.g. 12:00:00.0.*/
						goto error_exit;
					}
					mday = n;
					if (mon < 0 && year < 0 && cur_c == SLIM_C('-')) {
						next_not_tz_offset = slim_true;
					}
				}
			}

		/* continued characters */
		} else {
			start = pos - 1;
			periods = 0;
			while (pos < in_len) {
				cur_c = in_s[pos];
				if (!((cur_c >= SLIM_C('a') && cur_c <= SLIM_C('z')) ||
						(cur_c >= SLIM_C('A') && cur_c <= SLIM_C('Z')) ||
						cur_c == SLIM_C('.'))) {
					break;
				}
				if (cur_c == SLIM_C('.')) {
					periods++;
				}
				pos++;
			}
			len = pos - start;
			/*	If more than two characters match, it is valid.
				But, periods aren't included. Because "A." is mistaken in "AM". */
			if (len >= 2 + periods) {
				for (i = 0; i < SLIM_TOKEN_TIMEF_ENUMS; i++) {
					name = TimeEffectInfo_GetItemName(i);
					for (j = 0; j < len; j++) {
						cur_c = in_s[start + j];
						if (cur_c >= SLIM_C('a') && cur_c <= SLIM_C('z')) {
							cur_c -= SLIM_C('a') - SLIM_C('A');
						}
						if (cur_c != name[j]) {
							break;
						}
					}
					if (j == len) {
						break;
					}
 				}
				if (i == SLIM_TOKEN_TIMEF_ENUMS) {
					goto error_exit;
				}
				switch (cSlim_TimeWordEffect[i].type) {
				case SLIM_TIME_WORDTYPE_AMPM:
					am_pm = cSlim_TimeWordEffect[i].value;
					break;
				case SLIM_TIME_WORDTYPE_WEEKDAY:
					/* do nothing */
					break;
				case SLIM_TIME_WORDTYPE_MONTH:
					if (mon >= 0) {
						goto error_exit;
					}
					mon = cSlim_TimeWordEffect[i].value;
					break;
				case SLIM_TIME_WORDTYPE_TZAREA:
					tz_area = cSlim_TimeWordEffect[i].value;
					found_tz_area = slim_true;
					break;
				case SLIM_TIME_WORDTYPE_BCAD:
					bc_ad = cSlim_TimeWordEffect[i].value;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
			} else if (periods == 0 && len == 1) {
				if ((in_s[start] == SLIM_C('T') || in_s[start] == SLIM_C('t'))
					&& year >= 0 && mon >= 0 && mday >= 0) {
					/* do nothing */
				} else if ((in_s[start] == SLIM_C('Z') || in_s[start] == SLIM_C('z'))
					&& hour >= 0 && min >= 0) {
					tz_offset = 0;
					found_tz_offset = slim_true;
				} else {
					goto error_exit;
				}
			} else {
				goto error_exit;
			}
		}

		prev_c = SLIM_C(' ');
	}

	/* year, month and month-day can be omitted.
	assume omission of date as January 1, 1970
	If result is empty (because the parsing failed), then the date is unknown, 
	If the time is known but the date is not, The time corresponding to the given time of 1970-01-01, with the time zone UTC.
	http://www.w3.org/TR/2011/WD-html5-20110113/text-level-semantics.html#the-time-element*/
	if (year < 0 || mon < 0 || mday < 0) {
		if (in_need_date)
			goto error_exit;
		year = 70;
		mon = 0;
		mday = 1;
		found_tz_offset = slim_false;
		fill_omission = slim_true;
	}
	/*	All hour, minute and second can be omitted.
		Or, only second can be omitted.
		In the case of them, an omitted thing is handled as 0. */
	if (hour < 0) {
		/*If neither the date nor the time are known The null value.
		http://www.w3.org/TR/2011/WD-html5-20110113/text-level-semantics.html#the-time-element*/
		if (fill_omission)
			goto error_exit;
		hour = 0;
		min = 0;
		sec = 0;
		msec = 0;
		found_tz_offset = slim_false;
	} else if (sec < 0) {
		sec = 0;
		msec = 0;
	} else if (msec < 0) {
		msec = 0;
	}

	if (am_pm != -1) {
		if (am_pm == 1) { /* PM */
			/* 12:00 PM and 0:00 PM are evaluated as midday. */
			if (hour != 12) {
				hour += 12;
			}
		} else { /* AM */
			SLIM_ASSERT(am_pm == 0);
			/* 12:00 AM and 0:00 AM are evaluated as midnight. */
			if (hour == 12) {
				hour = 0;
			}
		}
	}

	if (bc_ad == -1) {
		if (year < 100) {
			if (in_flag & SLIM_TIME_YEAR_CORRECT_STATIC) {
				/* added 1900 simply(the same as JavaScript). */
				year += 1900;
			} else {
				SLIM_ASSERT(in_flag & SLIM_TIME_YEAR_CORRECT_DYNAMIC);
				if (slimGetCurrentDatePeer(&date.year, &date.mon, &date.mday,
						&date.hour, &date.min, &date.sec, &date.msec) == SLIM_E_OK) {
					/*	corrected within 80 before and 19 after the current
						year(the same as Java). */
					SLIM_ASSERT(date.year >= 100);
					year += date.year - (date.year % 100);
					if (year < date.year - 80) {
						year += 100;
					} else if (year > date.year + 19) {
						year -= 100;
					}
				} else {
					/*	Ugh!: Nothing can be done. Under 90 is corrected the 2000's.
						Beyond 90 is corrected the 1900's. */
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
		SLIM_ASSERT(bc_ad == 1);
		/* do nothing */
	}

	if (found_tz_offset) {
		min += tz_offset;
	} else {
		/*	time-zone area is ignored when there is time-zone offset.
			e.g. EST-0100 is evaluated as GMT-0100.	*/
 		if (found_tz_area) {
			min += tz_area;
		}
	}

	date.year = year;
	date.mon = mon;
	date.mday = mday;
	date.hour = hour;
	date.min = min;
	date.sec = sec;
	date.msec = msec;

	if (found_tz_offset || found_tz_area || (in_flag & SLIM_TIME_TMZ_CORRECT_GMT)) {
		slim_time_utctime(&date, out_time);
	} else {
		/*	When it has neither time-zone offset nor time-zone area,
			it is handled as region time. */
		slim_time_regiontime(&date, out_time);
	}

	return sii_true;

error_exit:
	return sii_false;
}

/*
	The specification of slim_time_format().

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
		%% - a literal `%' character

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

	* If the out_s is slim_nil, this function does not actually write anything, but instead
	  returns the number of characters it would have written.

	* The following is the typical example of the in_format.

		"%A, %d-%b-%y %H:%M:%S GMT%Z"	--- rfc850 old HTTP format
		"%a, %d %b %Y %H:%M:%S GMT%Z"	--- rfc1123 HTTP format
		"%a %b %d %H:%M:%S %Y"			--- ctime, asctime format
		"%Y%m%dT%H%M%S%#z"				--- ISO8601 compact format
		"%Y-%m-%dT%H:%M:%S%#z"			--- ISO8601 format compatible with W3C DTF and rfc3339
		"%a %b %#d %H:%M:%S UTC%Z %E"	--- Date.toString() of IE JScript format.
		"%a %b %d %H:%M:%S GMT%Z %Y"	--- Date.toString() of Mozilla JavaScript format.
*/
SLIM_API slim_int
slim_time_format(slim_char *out_s, slim_int in_maxsize, slim_char *in_format,
		slim_date *in_date)
{
	/*	Caution : Don't write in the out_s directly except the terminating null character.
		Use slim_time_output_char(), slim_time_output_str() or slim_time_output_num(). */

	slim_int rest;
	slim_bool sharp;
	slim_int n;
	slim_char *s;
	slim_char c;

	SLIM_ENTER(slim_time_format);

	if (out_s) {
		rest = in_maxsize;
	} else {
		rest = 0;
	}

	while (out_s == slim_nil || rest > 0) {
		switch (*in_format) {
		case SLIM_C('\0'): /* found the end of format string */
			goto exit;
		case SLIM_C('%'): /* found % character */
			in_format++;
			if (*in_format == SLIM_C('#')) { /* found # character */
				sharp = slim_true;
				in_format++;
			} else { /* not found # character */
				sharp = slim_false;
			}
			switch (*in_format++) {
			case SLIM_C('\0'): /* found the end of format string */
				goto exit;
			case SLIM_C('a'): /* output abbreviated week-day name */
				slim_time_output_str(WeekDay_GetItemName(in_date->wday), 3, &rest, &out_s);
				break;
			case SLIM_C('A'): /* output full week-day name */
				slim_time_output_str(WeekDay_GetItemName(in_date->wday), -1, &rest, &out_s);
				break;
			case SLIM_C('b'): /* output abbreviated month name */
				slim_time_output_str(Month_GetItemName(in_date->mon), 3, &rest, &out_s);
				break;
			case SLIM_C('B'): /* output full month name */
				slim_time_output_str(Month_GetItemName(in_date->mon), -1, &rest, &out_s);
				break;
			case SLIM_C('d'): /* output day of the month as a decimal number */
				slim_time_output_num(in_date->mday, 2, sharp, &rest, &out_s);
				break;
			case SLIM_C('E'): /* output year as a decimal number with a century */
				/*	If year is negative or zero, B.C. string is added backward.
					If year is positive, A.D. string is not added backward. */
				if (in_date->year > 0) {
					slim_time_output_num(in_date->year, -1, sharp, &rest, &out_s);
				} else {
					n = -in_date->year + 1;
					slim_time_output_num(n, -1, sharp, &rest, &out_s);
					slim_time_output_str(SLIM_T(" B.C."), -1, &rest, &out_s);
				}
				break;
			case SLIM_C('F'): /* output millisecond as a decimal number */
				slim_time_output_num(in_date->msec, 3, sharp, &rest, &out_s);
				break;
			case SLIM_C('H'): /* output hour as a decimal number using a 24-hour clock */
				slim_time_output_num(in_date->hour, 2, sharp, &rest, &out_s);
				break;
			case SLIM_C('I'): /* output hour as a decimal number using a 12-hour clock */
				/* midnight is 12:00 AM, midday is 12:00 PM */
				n = in_date->hour % 12;
				if (n == 0) {
					n = 12;
				}
				slim_time_output_num(n, 2, sharp, &rest, &out_s);
				break;
			case SLIM_C('j'): /* output day of the year as a decimal number */
				slim_time_output_num(in_date->yday, 3, sharp, &rest, &out_s);
				break;
			case SLIM_C('m'): /* output month as a decimal number */
				/* 1 means January, so in_date->mon + 1 */
				slim_time_output_num(in_date->mon + 1, 2, sharp, &rest, &out_s);
				break;
			case SLIM_C('M'): /* output minute as a decimal number */
				slim_time_output_num(in_date->min, 2, sharp, &rest, &out_s);
				break;
			case SLIM_C('p'): /* output either AP or PM */
				/* midday is 12:00 PM */
				if (in_date->hour < 12) {
					s = SLIM_T("AM");
				} else {
					s = SLIM_T("PM");
				}
				slim_time_output_str(s, -1, &rest, &out_s);
				break;
			case SLIM_C('S'): /* output second as a decimal number */
				slim_time_output_num(in_date->sec, 2, sharp, &rest, &out_s);
				break;
			case SLIM_C('w'): /* output day of the week as a decimal, Sunday being 0 */
				slim_time_output_num(in_date->wday, 1, sharp, &rest, &out_s);
				break;
			case SLIM_C('y'): /* output year as a decimal number without a century */
				/* If year is negative, minus is added at head. */
				slim_time_output_num(in_date->year, 2, sharp, &rest, &out_s);
				break;
			case SLIM_C('Y'): /* output year as a decimal number with a century */
				/* If year is negative, minus is added at head. */
				slim_time_output_num(in_date->year, -1, sharp, &rest, &out_s);
				break;
			case SLIM_C('z'): /* output time-zone offset as sign and "hh:mm" format */
				n = slim_time_tzoffset();
				if (n == 0) {
					if (!sharp)
						break;
					c = SLIM_C('Z');
				} else if (n > 0) {
					c = SLIM_C('-');
				} else {
					c = SLIM_C('+');
					n = -n;
				}
				slim_time_output_char(c, &rest, &out_s);
				if (n != 0) {
					slim_time_output_num((n / SLIM_TIME_MINS_PER_HOUR), 2, slim_false, &rest, &out_s);
					slim_time_output_char(SLIM_C(':'), &rest, &out_s);
					slim_time_output_num((n % SLIM_TIME_MINS_PER_HOUR), 2, slim_false, &rest, &out_s);
				}
				break;
			case SLIM_C('Z'): /* output time-zone offset as a sign and a decimal number */
				n = slim_time_tzoffset();
				if (n == 0) {
					if (!sharp)
						break;
					c = SLIM_C('Z');
				} else if (n > 0) {
					c = SLIM_C('-');
				} else {
					c = SLIM_C('+');
					n = -n;
				}
				slim_time_output_char(c, &rest, &out_s);
				if (n != 0) {
					n = (n / SLIM_TIME_MINS_PER_HOUR) * 100 + n % SLIM_TIME_MINS_PER_HOUR;
					slim_time_output_num(n, 4, slim_false, &rest, &out_s);
				}
				break;
			case SLIM_C('%'): /* output a literal % character */
				slim_time_output_char(SLIM_C('%'), &rest, &out_s);
				break;
			/* The following is being supported with strftime(). But it isn't supported. */
			case SLIM_C('c'): /* proper expression of date and time */
			case SLIM_C('U'): /* number of year-week(start is Sun) */
			case SLIM_C('W'): /* number of year-week(start is Mon) */
			case SLIM_C('x'): /* proper expression of date */
			case SLIM_C('X'): /* proper expression of time */
				break;
			default: /* ignored */
				break;
			}
			break;
		default: /* output as is */
#if 0 /* If it is  multi-bytes character except euc and sjis, need first byte check. */
			if (is_first_byte(*in_format)) {
				slim_time_output_char(*in_format++, &rest, &out_s);
			}
#endif
			slim_time_output_char(*in_format++, &rest, &out_s);
			break;
		}
	}

exit:
	if (out_s == slim_nil) {
		return -rest;
	} else if (rest > 0) {
		*out_s = SLIM_C('\0');
		return in_maxsize - rest;
 	} else {
		return 0;
	}
}

/*
	The specification of slim_time_diffrence_sec().

	returns t1 - t2;

*/
slim_int
slim_time_difference_sec(slim_time *in_t1, slim_time *in_t2)
{
	slim_time *tmp;
	slim_bool negative = slim_false;
	slim_int sec;
	
	if (slim_time_cmp_less_than(in_t1, in_t2)) {
		/* swap t1 and t2, set negative */
		negative = slim_true;
		tmp = in_t2;
		in_t2 = in_t1;
		in_t1 = tmp;
	}
	sec = (in_t1->day - in_t2->day) * SLIM_TIME_SECS_PER_DAY + (in_t1->msec - in_t2->msec)/SLIM_TIME_MSECS_PER_SEC;
	if (negative)
		return -sec;
	return sec;
}

#ifdef SLIM_CONFIG_LOOM

#ifndef STB_PATCHES_170a
#include <sii/base.h>
#include <sii/peer_system.h>

sii_int
sii_peer_datetime_get_current_datetime(sii_int *out_year, sii_int *out_mon, sii_int * out_mday,
    sii_int *out_hour, sii_int *out_min, sii_int *out_sec, sii_int *out_msec)
{
    /* Result should be based on region, and out_year should be Anno Domini. */
    return slimGetCurrentDatePeer(out_year, out_mon, out_mday, out_hour, out_min, out_sec, out_msec);
}

sii_int
sii_peer_datetime_get_tzoffset(void)
{
	return slimGetTZOffsetPeer();
}

sii_int
sii_peer_tick_get_tick_count(void)
{
	return slimGetTickCountPeer();
}

#endif /* STB_PATCHES_170a */
#endif
