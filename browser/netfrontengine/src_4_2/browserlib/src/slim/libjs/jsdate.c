/*
	jsdate.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

#define JS_TIME_MONTHS_PER_YEAR (12)
#define JS_TIME_MAX_DAY (100000000)

struct TJSTime_ {
	slim_bool	fValidTime;
	slim_time	fTime;
};
typedef struct TJSTime_ TJSTime;

static void
TJSTime_SetTime(TJSTime *self, slim_bool in_b, slim_time *in_time)
{
	if (in_b && in_time) {
		self->fValidTime = slim_true;
		self->fTime = *in_time;
	} else {
		self->fValidTime = slim_false;
	}
}

/* change type slim_time to slim_date */

enum {
	JS_DATE_TZ_LOCAL, JS_DATE_TZ_UTC
};

/* get / set member of slim_date */

enum {
	JS_DATE_FULLYEAR, JS_DATE_MON, JS_DATE_MDAY,
	JS_DATE_HOUR, JS_DATE_MIN, JS_DATE_SEC, JS_DATE_MSEC,
	JS_DATE_WDAY, JS_DATE_TIME, JS_DATE_TZOFFSET, JS_DATE_YEAR
};

static slim_int
slim_date_get(slim_date *in_date, slim_int in_member)
{
	switch(in_member) {
	case JS_DATE_FULLYEAR:
		return in_date->year;
	case JS_DATE_YEAR:
		return in_date->year - 1900; /* JS 1.3 */
	case JS_DATE_MON:
		return in_date->mon;
	case JS_DATE_MDAY:
		return in_date->mday;
	case JS_DATE_HOUR:
		return in_date->hour;
	case JS_DATE_MIN:
		return in_date->min;
	case JS_DATE_SEC:
		return in_date->sec;
	case JS_DATE_MSEC:
		return in_date->msec;
	case JS_DATE_WDAY:
		return in_date->wday;
	}
	SLIM_ASSERT(slim_false);
	return 0;
}

static slim_int
slim_time_get(slim_time *in_time, slim_int in_zone, slim_int in_member)
{
	slim_date sdate;
	if (in_zone == JS_DATE_TZ_LOCAL) {
		slim_time_regiondate(in_time, &sdate);
	} else {
		slim_time_utcdate(in_time, &sdate);
	}
	return slim_date_get(&sdate, in_member);
}

static slim_bool
slim_time_clip(slim_time *inout_time)
{
	return ((inout_time->day >= -JS_TIME_MAX_DAY && inout_time->day < JS_TIME_MAX_DAY) ||
		inout_time->day == JS_TIME_MAX_DAY && inout_time->msec == 0);
}

static void
JSDate_AdjustTime(TJSValue *inout_mday, TJSValue *inout_hour, TJSValue *inout_min,
					TJSValue *inout_sec, TJSValue *inout_msec, TJSContext in_cnt)
{
	TJSValue_AdjustInt(inout_sec, inout_msec, SLIM_TIME_MSECS_PER_SEC, in_cnt);
	TJSValue_AdjustInt(inout_min, inout_sec, SLIM_TIME_SECS_PER_MIN, in_cnt);
	TJSValue_AdjustInt(inout_hour, inout_min, SLIM_TIME_MINS_PER_HOUR, in_cnt);
	TJSValue_AdjustInt(inout_mday, inout_hour, SLIM_TIME_HOURS_PER_DAY, in_cnt);
}

/* Number type => slim_time */

static slim_bool
TJSValue_ToTime(TJSValue *in_s, TJSContext in_cnt, slim_time *out_time)
{
	TJSValue msec, day;

	if (!TJSValue_IsFinite(in_s))
		return slim_false;
	TJSValue_SetInt(&day, 0);
	msec = *in_s;
	TJSValue_AdjustInt(&day, &msec, SLIM_TIME_MSECS_PER_DAY, in_cnt);
	out_time->msec = TJSValue_ToInt32(&msec, in_cnt);
	out_time->day = TJSValue_ToInt32(&day, in_cnt);
	return slim_true;
}

/* slim_time => Number type */

void
TJSValue_SetTime(TJSValue *self, slim_bool in_valid, slim_time *in_time, TJSContext in_cnt)
{
	if (in_valid && TJSContext_CheckUseDouble(in_cnt)) {
		TJSValue_FromDouble(self, JS_PRM_INT, in_time->msec + in_time->day *
			(slim_double)SLIM_TIME_MSECS_PER_DAY);
	} else {
		TJSValue_SetNaN(self);
	}
}

static TJSString
jsdate_default_make_date_string(slim_bool in_valid, slim_time *in_time, slim_int in_type, slim_int in_charset)
{
	slim_char *format, *str;
	slim_date sdate;
	slim_int len;
	TJSString js;

	if (!in_valid) {
		/* invalid date */
		return JSString_NewSS(SLIM_T("NaN"), 3);
	}

	if (in_type == JS_DATE_FORMAT_TOUTCSTRING) {
		slim_time_utcdate(in_time, &sdate);
	} else {
		slim_time_regiondate(in_time, &sdate);
	}

	switch(in_type) {
	default:
	case JS_DATE_FORMAT_TOSTRING:
		format = SLIM_T("%a %b %d %H:%M:%S UTC%Z %Y"); break;
	case JS_DATE_FORMAT_TODATESTRING:
		format = SLIM_T("%a %b %d %Y"); break;
	case JS_DATE_FORMAT_TOTIMESTRING:
		format = SLIM_T("%H:%M:%S UTC%Z"); break;
	case JS_DATE_FORMAT_TOLOCALESTRING:
		format = SLIM_T("%A, %B %d, %Y %H:%M:%S"); break;
	case JS_DATE_FORMAT_TOLOCALEDATESTRING:
		format = SLIM_T("%A, %B %d, %Y"); break;
	case JS_DATE_FORMAT_TOLOCALETIMESTRING:
		format = SLIM_T("%H:%M:%S"); break;
	case JS_DATE_FORMAT_TOUTCSTRING:
		format = SLIM_T("%a, %d %b %Y %H:%M:%S UTC"); break;
	}
	len = slim_time_format(slim_nil, 0, format, &sdate);
	js = JSString_NewSS(slim_nil, len);
	if (js) {
		str = TJSString_Lock(js);
		slim_time_format(str, len, format, &sdate);
		TJSString_SetLengthX(js, len);	/* adjust length to actural bytes */
		TJSString_Unlock(js);
	}
	return js;
}

static TJSString
TJSTime_MakeString(TJSTime *in_time, slim_int in_type, TJSContext in_cnt)
{
	slim_int charset;
	jsdate_make_date_string_proc proc;
	charset = TJSContext_CharSet(in_cnt);
	proc = TJSContext_MakeDateStringProc(in_cnt);
	if (proc)
		return (*proc)(in_time->fValidTime, &in_time->fTime, in_type, charset);
	return jsdate_default_make_date_string(in_time->fValidTime, &in_time->fTime, in_type, charset);
}

/* */
#ifdef SLIM_CONFIG_USE_HBBTV
void
#else
static void
#endif
TJSDateObject_SetTime(TJSClass *in_class, TJSObject self, TJSTime *in_jstime)
{
	TJSValue v;

	if (in_jstime->fValidTime) {
		v.uIntpair.fType = JS_PRM_TIME;
		v.uIntpair.fInt1 = in_jstime->fTime.day;
		v.uIntpair.fInt2 = in_jstime->fTime.msec;
	} else {
		TJSValue_SetNaN(&v);
	}
	TJSObject_SetValue(in_class, self, &v);
}

#ifdef SLIM_CONFIG_USE_HBBTV
void
TJSDateObject_SetTimeFromTime(TJSClass *in_class, TJSObject self, slim_time *in_time)
{
	TJSValue v;
	
	v.uIntpair.fType = JS_PRM_TIME;
	v.uIntpair.fInt1 = in_time->day;
	v.uIntpair.fInt2 = in_time->msec;
	TJSObject_SetValue(in_class, self, &v);
}
#endif /* SLIM_CONFIG_USE_HBBTV */

static void
TJSDateObject_Time(TJSClass *in_class, TJSObject self, TJSTime *out_jstime)
{
	TJSValue v;

	TJSObject_Value(in_class, self, &v);
	if (TJSValue_Type(&v) == JS_PRM_TIME) {
		out_jstime->fValidTime = slim_true;
		out_jstime->fTime.day = v.uIntpair.fInt1;
		out_jstime->fTime.msec = v.uIntpair.fInt2;
	} else {
		SLIM_ASSERT(TJSValue_IsNaN(&v));
		out_jstime->fValidTime = slim_false;
	}
}

/* Date class */

slim_char *
TJSDateObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Date;
}

slim_int
TJSDateObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	if (in_hint == JS_HINT_NOHINT)
		in_hint = JS_HINT_STRING;
	return TJSObject_DefaultValue(in_thrd, self, in_hint, in_retry);
}

/*
	in_member is in_reg[0]'s member type. 

	if (in_member == JS_DATE_HOUR), 
	in_reg[0] is hour, in_reg[1] is min, ...

 */

static slim_bool
JSDate_RegToTime(TJSRegArray *in_reg, slim_int in_member, slim_date *in_date,
				   slim_int in_zone, TJSContext in_cnt, slim_time *out_time)
{
	TJSValue v[7];
	slim_int i, l, y, year;
	slim_date sdate, sdate2;

	if (in_member == JS_DATE_YEAR) {
		year = JS_DATE_YEAR;
		in_member = JS_DATE_FULLYEAR;
	} else {
		year = JS_DATE_FULLYEAR;
	}
	l = TJSRegArray_Length(in_reg);
	for(i = 0; i < 7; i++) {
		if (i >= in_member && i < in_member + l) {
			TJSRegArray_GetItem(in_reg, i - in_member, v + i);
			SLIM_ASSERT(TJSValue_IsNumber(v + i));
			TJSValue_ToNumber(v + i, in_cnt, v + i);
		} else {
			TJSValue_SetInt(v + i, slim_date_get(in_date, i));
		}
		if (!TJSValue_IsFinite(v + i))
			return slim_false;
		TJSValue_ToInteger(v + i, in_cnt,  v + i);
	}
	/* v[0] is year  */
	if (year == JS_DATE_YEAR && TJSValue_ClipInt32(v, &y) && y >= 0 && y <= 99)
		TJSValue_SetInt(v, y + 1900);
	JSDate_AdjustTime(v + 2, v + 3, v + 4, v + 5, v + 6, in_cnt);
	TJSValue_AdjustInt(v, v + 1, JS_TIME_MONTHS_PER_YEAR, in_cnt);
	sdate.year = TJSValue_ToInt32(v, in_cnt);
	sdate.mon = TJSValue_ToInt32(v + 1, in_cnt);
	sdate.mday = 1;
	sdate.hour = TJSValue_ToInt32(v + 3, in_cnt);
	sdate.min = TJSValue_ToInt32(v + 4, in_cnt);
	sdate.sec = TJSValue_ToInt32(v + 5, in_cnt);
	sdate.msec = TJSValue_ToInt32(v + 6, in_cnt);
	if (in_zone == JS_DATE_TZ_LOCAL) {
		slim_time_regiontime(&sdate, out_time);
		slim_time_regiondate(out_time, &sdate2);
	} else {
		slim_time_utctime(&sdate, out_time);
		slim_time_utcdate(out_time, &sdate2);
	}
	if (sdate.year != sdate2.year || sdate.mon != sdate2.mon ||	sdate2.mday != 1)
		return slim_false;
	out_time->day += TJSValue_ToInt32(v + 2, in_cnt) - 1;
	return slim_true;
}

/* Date() */

void
TJSGlobalObject_Date(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					TJSRegArray *in_reg)
{
	slim_int i, len;
	slim_time stime;
	slim_date sdate;
	slim_bool b;
	TJSString ts;
	TJSTime jstime;
	TJSValue v;
	TJSClass *classe;
	TJSObject context_object, date_prototype;
	classe = TJSThread_JSClass(in_thrd);

	len = TJSRegArray_Length(in_reg);
	if (len == 1) {
		/* new Date(value) */
		if (!TJSRegArray_ToPrimitive(in_thrd, in_reg, 0, JS_HINT_NOHINT))
			return;
	} else {
		/* new Date() */
		/* new Date(year, month [, date, hours, minutes, seconds, ms]) */
		for(i = 0; i < len; i++) {
			if (!TJSRegArray_ToNumber(in_thrd, in_reg, i, slim_nil))
				return;
		}
	}
	if (len == 0 || TJSThread_IsInvokedByCall(in_thrd)) {
		b = TJSExactTime_CurrentTime(&classe->fExactTime, &stime);
	} else if (len == 1) {
		TJSRegArray_GetItemX(in_reg, 0, &v);
		if (TJSValue_IsString(&v)) {
			ts = TJSValue_JS(&v);
			b = slim_time_parse(TJSString_Lock(ts), TJSString_Length(ts),
				SLIM_TIME_YEAR_CORRECT_STATIC, &stime);
			TJSString_Unlock(ts);
		} else {
			b = TJSValue_ToTime(&v, TJSThread_Context(in_thrd), &stime);
		}
	} else {
		SLIM_ASSERT(len >= 2);
		sdate.year = sdate.mon = 0;
		sdate.mday = 1;
		sdate.hour = sdate.min = sdate.sec = sdate.msec = 0;
		b = JSDate_RegToTime(in_reg, JS_DATE_YEAR, &sdate, JS_DATE_TZ_LOCAL, TJSThread_Context(in_thrd), &stime);
	}

	TJSTime_SetTime(&jstime, b, &stime);

	if (TJSThread_IsInvokedByCall(in_thrd)) {
		ts = TJSTime_MakeString(&jstime, JS_DATE_FORMAT_TOSTRING, TJSThread_Context(in_thrd));
		if (ts) {
			TJSThread_ReturnSetTS(in_thrd, ts);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
	} else {
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		date_prototype = JSDateConstructor_GetPrototype(in_thrd, context_object);
		TJSObject_SetClass(classe, in_this, classe->fJSDateObjectClass);
		TJSObject_SetPrototype(classe, in_this, date_prototype);
		TJSDateObject_SetTime(classe, in_this, &jstime);
		TJSThread_ReturnSetObj(in_thrd, in_this);
	}
}

/* Date.parse(string) */
void
TJSDate_parse(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSString ts;
	slim_bool b;
	TJSValue v;
	slim_time stime;

	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;
	b = slim_time_parse(TJSString_Lock(ts), TJSString_Length(ts),
		SLIM_TIME_YEAR_CORRECT_STATIC, &stime);
	TJSString_Unlock(ts);
	b = b && slim_time_clip(&stime);

	TJSValue_SetTime(&v, b, &stime, TJSThread_Context(in_thrd));
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSDate_UTC(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_int len, i;
	slim_date sdate;
	slim_time stime;
	slim_bool b;
	TJSValue v;

	len = TJSRegArray_Length(in_reg);
	/* Date.UTC(year, month [, date, hours, minutes, seconds, ms]) */
	for(i = 0; i < len; i++) {
		if (!TJSRegArray_ToNumber(in_thrd, in_reg, i, slim_nil))
			return;
	}
	sdate.year = sdate.mon = 0;
	sdate.mday = 1;
	sdate.hour = sdate.min = sdate.sec = sdate.msec = 0;
	b = JSDate_RegToTime(in_reg, JS_DATE_YEAR, &sdate, JS_DATE_TZ_UTC, TJSThread_Context(in_thrd), &stime) &&
		slim_time_clip(&stime);
	TJSValue_SetTime(&v, b, &stime, TJSThread_Context(in_thrd));
	TJSThread_ReturnSet(in_thrd, &v);
}


slim_bool
TJSDate_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCCodeObj(in_thrd, self, in_context_object, classe->fJSDate_BindDelayCCodeObj,
		classe->fJSDate_Size_BindDelayCCodeObj);
}

/* Date.prototype.xxx */

void
TJSDatePrototype_toMiscString(TJSThread in_thrd, TJSObject in_date, slim_int in_type)
{
	TJSString ts;
	TJSTime jstime;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSDateConstructor_Instanceof(classe, in_date)) {
 		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_date);
		return;
	}

	TJSDateObject_Time(classe, in_date, &jstime);
	ts = TJSTime_MakeString(&jstime, in_type, TJSThread_Context(in_thrd));
	if (ts) {
		TJSThread_ReturnSetTS(in_thrd, ts);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

void
TJSDatePrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSDatePrototype_toMiscString(in_thrd, in_this, JS_DATE_FORMAT_TOSTRING);
}

void
TJSDatePrototype_toDateString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSDatePrototype_toMiscString(in_thrd, in_this, JS_DATE_FORMAT_TODATESTRING);
}

void
TJSDatePrototype_toTimeString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSDatePrototype_toMiscString(in_thrd, in_this, JS_DATE_FORMAT_TOTIMESTRING);
}

void
TJSDatePrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSDatePrototype_toMiscString(in_thrd, in_this, JS_DATE_FORMAT_TOLOCALESTRING);
}

void
TJSDatePrototype_toLocaleDateString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSDatePrototype_toMiscString(in_thrd, in_this, JS_DATE_FORMAT_TOLOCALEDATESTRING);
}

void
TJSDatePrototype_toLocaleTimeString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSDatePrototype_toMiscString(in_thrd, in_this, JS_DATE_FORMAT_TOLOCALETIMESTRING);
}

void
TJSDatePrototype_toUTCString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSDatePrototype_toMiscString(in_thrd, in_this, JS_DATE_FORMAT_TOUTCSTRING);
}

static void
TJSDateObject_Member(TJSClass *in_class, TJSObject self, slim_int in_zone,
						   slim_int in_member, TJSContext in_cnt, TJSValue *out_v)
{
	TJSTime jstime;

	TJSDateObject_Time(in_class, self, &jstime);
	if (jstime.fValidTime) {
		if (in_member == JS_DATE_TIME) {
			TJSValue_SetTime(out_v, slim_true, &jstime.fTime, in_cnt);
		} else if (in_member == JS_DATE_TZOFFSET) {
			TJSValue_SetInt(out_v, slim_time_tzoffset());
		} else {
			TJSValue_SetInt(out_v, slim_time_get(&jstime.fTime, in_zone, in_member));
		}
	} else {
		TJSValue_SetNaN(out_v);
	}
}

static void
TJSDatePrototype_getMisc(TJSThread in_thrd, TJSObject in_date,
							slim_int in_zone, slim_int in_member)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSDateConstructor_Instanceof(classe, in_date)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_date);
	} else {
		TJSDateObject_Member(classe, in_date, in_zone, in_member, TJSThread_Context(in_thrd), &v);
		TJSThread_ReturnSet(in_thrd, &v);
	}
}

void
TJSDatePrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_TIME);
}

void
TJSDatePrototype_getTime(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_TIME);
}

void
TJSDatePrototype_getYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	/* Year = FullYear - 1900; (JS 1.3) */
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_YEAR);
}

void
TJSDatePrototype_getFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_FULLYEAR);
}

void
TJSDatePrototype_getUTCFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_FULLYEAR);
}

void
TJSDatePrototype_getMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_MON);
}

void
TJSDatePrototype_getUTCMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_MON);
}

void
TJSDatePrototype_getDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_MDAY);
}

void
TJSDatePrototype_getUTCDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_MDAY);
}

void
TJSDatePrototype_getDay(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_WDAY);
}

void
TJSDatePrototype_getUTCDay(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_WDAY);
}

void
TJSDatePrototype_getHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_HOUR);
}

void
TJSDatePrototype_getUTCHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_HOUR);
}

void
TJSDatePrototype_getMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_MIN);
}

void
TJSDatePrototype_getUTCMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_MIN);
}

void
TJSDatePrototype_getSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_SEC);
}

void
TJSDatePrototype_getUTCSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_SEC);
}

void
TJSDatePrototype_getMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_LOCAL, JS_DATE_MSEC);
}

void
TJSDatePrototype_getUTCMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_MSEC);
}

void
TJSDatePrototype_getTimezoneOffset(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						TJSRegArray *in_reg)
{
	TJSDatePrototype_getMisc(in_thrd, in_this, JS_DATE_TZ_UTC, JS_DATE_TZOFFSET);
}

/*
	out_v is a number value which indicates resulted time.
 */

static void
TJSDateObject_SetMember(TJSClass *in_class, TJSObject in_date, TJSRegArray *in_reg,
						slim_int in_zone, slim_int in_member, TJSContext in_cnt, TJSValue *out_v)
{
	TJSTime jstime;
	slim_date sdate;
	slim_time stime;
	slim_bool b = slim_false;

	TJSDateObject_Time(in_class, in_date, &jstime);
	if ((jstime.fValidTime || in_member == JS_DATE_YEAR || in_member == JS_DATE_FULLYEAR) &&
		TJSRegArray_Length(in_reg) > 0) {
		if (!jstime.fValidTime) {
			sdate.year = sdate.mon = 0;
			sdate.mday = 1;
			sdate.hour = sdate.min = sdate.sec = sdate.msec = 0;
		} else if (in_zone == JS_DATE_TZ_LOCAL) {
			slim_time_regiondate(&jstime.fTime, &sdate);
		} else {
			slim_time_utcdate(&jstime.fTime, &sdate);
		}
		b = JSDate_RegToTime(in_reg, in_member, &sdate, in_zone, in_cnt, &stime) &&
			slim_time_clip(&stime);
	}
	/* set a time to this.[[value]]. */
	TJSTime_SetTime(&jstime, b, &stime);
	TJSDateObject_SetTime(in_class, in_date, &jstime);
	/* return value is a number value */
	TJSValue_SetTime(out_v, b, &stime, in_cnt);
}

static void
TJSDatePrototype_setMisc(TJSThread in_thrd, TJSObject in_this, TJSRegArray *in_reg,
							slim_int in_zone, slim_int in_member)
{
	slim_int i;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSDateConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	for(i = 0; i < TJSRegArray_Length(in_reg); i++) {
		if (!TJSRegArray_ToNumber(in_thrd, in_reg, i, slim_nil))
			return;
	}
	TJSDateObject_SetMember(classe, in_this, in_reg, in_zone, in_member, TJSThread_Context(in_thrd), &v);
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSDatePrototype_setTime(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSValue v;
	TJSTime jstime;
	slim_time stime;
	slim_bool b;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSDateConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	b = TJSValue_ToTime(&v, TJSThread_Context(in_thrd), &stime) && slim_time_clip(&stime);
	/* this.[[value]] is a time value */
	TJSTime_SetTime(&jstime, b, &stime);
	TJSDateObject_SetTime(classe, in_this, &jstime);
	/* return value is a number value */
	TJSValue_SetTime(&v, b, &stime, TJSThread_Context(in_thrd));
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSDatePrototype_setYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	if (TJSRegArray_Length(in_reg) > 1)
		TJSRegArray_SetLength(in_reg, 1);
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_YEAR);
}

void
TJSDatePrototype_setMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_MSEC);
}

void
TJSDatePrototype_setUTCMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_UTC, JS_DATE_MSEC);
}

void
TJSDatePrototype_setSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_SEC);
}

void
TJSDatePrototype_setUTCSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_UTC, JS_DATE_SEC);
}

void
TJSDatePrototype_setMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_MIN);
}

void
TJSDatePrototype_setUTCMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_UTC, JS_DATE_MIN);
}

void
TJSDatePrototype_setHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_HOUR);
}

void
TJSDatePrototype_setUTCHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_UTC, JS_DATE_HOUR);
}

void
TJSDatePrototype_setDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	if (TJSRegArray_Length(in_reg) > 1)
		TJSRegArray_SetLength(in_reg, 1);
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_MDAY);
}

void
TJSDatePrototype_setUTCDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	if (TJSRegArray_Length(in_reg) > 1)
		TJSRegArray_SetLength(in_reg, 1);
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_UTC, JS_DATE_MDAY);
}

void
TJSDatePrototype_setMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	if (TJSRegArray_Length(in_reg) > 2)
		TJSRegArray_SetLength(in_reg, 2);
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_MON);
}

void
TJSDatePrototype_setUTCMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	if (TJSRegArray_Length(in_reg) > 2)
		TJSRegArray_SetLength(in_reg, 2);
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_UTC, JS_DATE_MON);
}

void
TJSDatePrototype_setFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	if (TJSRegArray_Length(in_reg) > 3)
		TJSRegArray_SetLength(in_reg, 3);
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_LOCAL, JS_DATE_FULLYEAR);
}

void
TJSDatePrototype_setUTCFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	if (TJSRegArray_Length(in_reg) > 3)
		TJSRegArray_SetLength(in_reg, 3);
	TJSDatePrototype_setMisc(in_thrd, in_this, in_reg, JS_DATE_TZ_UTC, JS_DATE_FULLYEAR);
}

TJSObject
JSDatePrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSTime jstime;
	TJSObject obj, object_prototype;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	obj = JSObject_New(in_thrd, in_state);
	if (!obj)
		return obj;
	TJSObject_SetClass(classe, obj, classe->fJSDateObjectClass);
	TJSObject_SetPrototype(classe, obj, object_prototype);
	TJSTime_SetTime(&jstime, slim_false, slim_nil);
	TJSDateObject_SetTime(classe, obj, &jstime);

	if (!TJSObject_PutDelayCCodeObj(in_thrd, obj, in_context_object, classe->fJSDatePrototype_BindDelayCCodeObj,
		classe->fJSDatePrototype_Size_BindDelayCCodeObj)) {
		TJSObject_GCUnlock(classe, obj);
		return js_obj_nil;
	}
	return obj;
}

/* API */

slim_bool
JSDateConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_Date);
}

slim_bool
JSDateConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj)
{
	return (TJSObject_Class(in_class, in_obj) == in_class->fJSDateObjectClass);
}

TJSObject
JSDateConstructor_GetPrototype(TJSThread self, TJSObject in_context_object)
{
	return TJSContextObject_GetPrototype(self, in_context_object, SLIM_TKNAM_JSTOKEN_Date, SLIM_TKLEN_JSTOKEN_Date,
		JS_CONTEXT_DATE_PROTOTYPE);
}

/**
 * Get the instance of slim_time from self.
 */
slim_bool
TJSDateObject_SlimTime(TJSClass *in_class, TJSObject self, slim_time *out_time)
{
	TJSTime jstime;

	TJSDateObject_Time(in_class, self, &jstime);
	*out_time = jstime.fTime;
	return jstime.fValidTime;
}
#endif /* end !SLIM_CONFIG_LOOM */
