/*
	slim_time_iso8601.c
	Copyright(c) 1996-2004 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libcore.h>

/* type */
enum{
	SLIM_TIME_ISO8601_YEAR = 0,
	SLIM_TIME_ISO8601_MONTH,
	SLIM_TIME_ISO8601_MDAY,
	SLIM_TIME_ISO8601_HOUR,
	SLIM_TIME_ISO8601_MINUTE,
	SLIM_TIME_ISO8601_SEC,
	SLIM_TIME_ISO8601_TZONE_HOUR,
	SLIM_TIME_ISO8601_TZONE_MINUTE,
	SLIM_TIME_ISO8601S
};


SLIM_ROM SLIM_PRIVATE slim_int cSlim_DigitsTable[] = {
	4, /* year */
	2, /* month */
	2, /* mday */
	2, /* hour */
	2, /* minute */
	2, /* sec */
	2, /* TZ */
};

/* function */

/* API */


/*
The formats are as follows. Exactly the components shown here must be present,
 with exactly this punctuation. Note that the "T" appears literally in the string,
 to indicate the beginning of the time element, as specified in ISO 8601. 

   Year:
      YYYY (eg 1997)
   Year and month:
      YYYY-MM (eg 1997-07)
   Complete date:
      YYYY-MM-DD (eg 1997-07-16)
   Complete date plus hours and minutes:
      YYYY-MM-DDThh:mmTZD (eg 1997-07-16T19:20+01:00)
   Complete date plus hours, minutes and seconds:
      YYYY-MM-DDThh:mm:ssTZD (eg 1997-07-16T19:20:30+01:00)
   Complete date plus hours, minutes, seconds and a decimal fraction of a
second
      YYYY-MM-DDThh:mm:ss.sTZD (eg 1997-07-16T19:20:30.45+01:00)
where:

     YYYY = four-digit year
     MM   = two-digit month (01=January, etc.)
     DD   = two-digit day of month (01 through 31)
     hh   = two digits of hour (00 through 23) (am/pm NOT allowed)
     mm   = two digits of minute (00 through 59)
     ss   = two digits of second (00 through 59)
     s    = one or more digits representing a decimal fraction of a second
     TZD  = time zone designator (Z or +hh:mm or -hh:mm)
This profile does not specify how many digits may be used to represent the decimal fraction of a second. An adopting standard that permits fractions of a second must specify both the minimum number of digits (a number greater than or equal to one) and the maximum number of digits (the maximum may be stated to be "unlimited").

This profile defines two ways of handling time zone offsets:

Times are expressed in UTC (Coordinated Universal Time), with a special UTC designator ("Z"). 
Times are expressed in local time, together with a time zone offset in hours and
 minutes. A time zone offset of "+hh:mm" indicates that the date/time uses a local time zone 
 which is "hh" hours and "mm" minutes ahead of UTC.
 A time zone offset of "-hh:mm" indicates that the date/time uses a local time zone 
 which is "hh" hours and "mm" minutes behind UTC. 
*/

/*
	out_time is utc time

	* supprot format *
  	19940217T100355			--- ISO8601 compact format
	1994-02-17T10:03:55		--- ISO8601 format

	* return value *
	slim_true = success
	slim_false = failed
*/
slim_bool
slim_time_iso8601_parse(slim_char *in_s, slim_int in_len, slim_time *out_time)
{
	slim_char cur_c;
	slim_date date;
	slim_bool found_tzone, found_utc;
	slim_int pos, cur_val, state, digits;
	slim_int data[SLIM_TIME_ISO8601S];

	for (pos = 0; pos < SLIM_TIME_ISO8601S; pos++){
		data[pos] = 0;
	}
	data[SLIM_TIME_ISO8601_MONTH] = 1;

	found_tzone = slim_false;
	found_utc = slim_false;
	state = SLIM_TIME_ISO8601_YEAR;
	digits = 0;
	pos = 0;
	cur_val = 0;

	while (pos < in_len){
		cur_c = in_s[pos];
		if (cur_c >= SLIM_C('0') && cur_c <= SLIM_C('9')){
			cur_val = cur_val * 10 + cur_c - SLIM_C('0');
			digits++;
			if (digits == cSlim_DigitsTable[state]){
				data[state] = cur_val;
				state++;
				cur_val = 0;
				digits = 0;
			}
		}else if (cur_c == SLIM_C('-') || cur_c == SLIM_C(':') || cur_c == SLIM_C('T')){
			if (digits != 0)
				return slim_false;	/* invalid format */
		}else if (cur_c == SLIM_C('z') || cur_c == SLIM_C('Z')){
			if (digits != 0)
				return slim_false;	/* invalid format */
			found_utc = slim_true;
		}else{
			return slim_false;	/* invalid format */
		}
		pos++;
	}

	if (digits != 0)
		return slim_false;	/* invalid format */

	date.year = data[SLIM_TIME_ISO8601_YEAR];
	date.mon = data[SLIM_TIME_ISO8601_MONTH] - 1;	/* slim's month is [0-11] */
	date.mday = data[SLIM_TIME_ISO8601_MDAY];
	date.hour = data[SLIM_TIME_ISO8601_HOUR];
	date.min = data[SLIM_TIME_ISO8601_MINUTE];
	date.sec = data[SLIM_TIME_ISO8601_SEC];
	date.msec = 0;

	if (found_tzone){
		date.hour -= data[SLIM_TIME_ISO8601_TZONE_HOUR];
		date.min -= data[SLIM_TIME_ISO8601_TZONE_MINUTE];
		slim_time_utctime(&date, out_time);
	}else if (found_utc){
		slim_time_utctime(&date, out_time);
	}else{
		slim_time_regiontime(&date, out_time);
	}
	return slim_true;
}

/*
	* support format *
	P2Y10M15DT10H30M20S		--- ISO8601 period time

    * return value *
	slim_true = success
	slim_false = failed
*/
slim_bool
slim_time_period_parse(slim_char *in_s, slim_int in_len, slim_date *out_date)
{
	slim_bool found_t_separator;
	slim_char cur_c;
	slim_int pos, cur_val, data[SLIM_TIME_ISO8601S];

	slim_ss_zapwhite(&in_s, &in_len);

	if (in_len == 0)
		return slim_false;
	
	if (in_s[0] != SLIM_C('P'))
		return slim_false;

	SLIM_SS_INC(in_s, in_len);

	/* tidy */
	for (pos = 0; pos < SLIM_TIME_ISO8601S; pos++){
		data[pos] = -1;
	}
	found_t_separator = slim_false;
	cur_val = 0;
	pos = 0;

	while (pos < in_len){
		cur_c = in_s[pos];
		if (cur_c >= SLIM_C('0') && cur_c <= SLIM_C('9')){
			cur_val = cur_val * 10 + cur_c - SLIM_C('0');
		}else{
			switch (cur_c){
			case 'Y':
			case 'y':
				data[SLIM_TIME_ISO8601_YEAR] = cur_val;
				break;
			case 'T':
			case 't':
				found_t_separator = slim_true;
				break;
			case 'M':
			case 'm':
				if (found_t_separator){
					data[SLIM_TIME_ISO8601_MINUTE] = cur_val;
				}else{
					data[SLIM_TIME_ISO8601_MONTH] = cur_val;
				}
				break;
			case 'D':
			case 'd':
				data[SLIM_TIME_ISO8601_MDAY] = cur_val;
				break;
			case 'H':
			case 'h':
				data[SLIM_TIME_ISO8601_HOUR] = cur_val;
				break;
			case 'S':
			case 's':
				data[SLIM_TIME_ISO8601_SEC] = cur_val;
				break;
			default:
				/* unknown charactor */
				return slim_false;
				break;
			}
			cur_val = 0;
		}
		pos++;
	}
	
	out_date->year = data[SLIM_TIME_ISO8601_YEAR];
	out_date->mon = data[SLIM_TIME_ISO8601_MONTH];	/* month is [0-11], but period time is [1-12]*/
	out_date->mday = data[SLIM_TIME_ISO8601_MDAY];
	out_date->hour = data[SLIM_TIME_ISO8601_HOUR];
	out_date->min = data[SLIM_TIME_ISO8601_MINUTE];
	out_date->sec = data[SLIM_TIME_ISO8601_SEC];
	out_date->wday = 0;
	out_date->yday = 0;
	out_date->msec = 0;
	return slim_true;
}
