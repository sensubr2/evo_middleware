/*
	slim_jscustom_calendar.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#define SLIM_JSCUSTOM_CALENDAR_METHODS	5
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTES 36

#define SLIM_WIDGET_FEATURE_CALENDAR SLIM_T("http://access-company.com/nfw/api/1.0/calendar");
#define SLIM_WIDGET_FEATURE_CALENDAR_GETEVENTS SLIM_T("http://access-company.com/nfw/api/1.0/calendar.getEvents");
#define SLIM_WIDGET_FEATURE_CALENDAR_SETEVENT SLIM_T("http://access-company.com/nfw/api/1.0/calendar.setEvent");
#define SLIM_WIDGET_FEATURE_CALENDAR_GETEVENTREPEAT SLIM_T("http://access-company.com/nfw/api/1.0/calendar.getEventRepeat");
#define SLIM_WIDGET_FEATURE_CALENDAR_SETEVENTREPEAT SLIM_T("http://access-company.com/nfw/api/1.0/calendar.setEventRepeat");
#define SLIM_WIDGET_FEATURE_CALENDAR_REMOVEEVENT SLIM_T("http://access-company.com/nfw/api/1.0/calendar.removeEvent");

static slim_int
JSCustom_Calendar_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
					  slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	*out_object = (slim_opaque)0;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
JSCustom_Calendar_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
JSCustom_Calendar_DAILY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_DAILY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_DAILY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_WEEKLY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_WEEKLY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_WEEKLY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_MONTHLY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_MONTHLY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MONTHLY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_YEARLY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_YEARLY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_YEARLY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_PRIVATE_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_PRIVATE_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_PRIVATE);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_PUBLIC_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_PUBLIC_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_PUBLIC);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_CONFIDENTIAL_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_CONFIDENTIAL_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_CONFIDENTIAL);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_JANUARY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_JANUARY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_JANUARY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_FEBRUARY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_FEBRUARY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FEBRUARY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_MARCH_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_MARCH_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MARCH);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_APRIL_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_APRIL_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_APRIL);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_MAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_MAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_JUNE_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_JUNE_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_JUNE);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_JULY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_JULY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_JULY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_AUGUST_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_AUGUST_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_AUGUST);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_SEPTEMBER_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_SEPTEMBER_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SEPTEMBER);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_OCTOBER_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_OCTOBER_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_OCTOBER);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_NOVEMBER_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_NOVEMBER_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_NOVEMBER);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_DECEMBER_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_DECEMBER_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_DECEMBER);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_SUNDAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_SUNDAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SUNDAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_MONDAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_MONDAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MONDAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_TUESDAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_TUESDAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_TUESDAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_WEDNESDAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_WEDNESDAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_WEDNESDAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_THURSDAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_THURSDAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_THURSDAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_FRIDAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_FRIDAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FRIDAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_SATURDAY_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_SATURDAY_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SATURDAY);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_FIRST_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_FIRST_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FIRST);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_SECOND_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_SECOND_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SECOND);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_THIRD_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_THIRD_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_THIRD);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_FOURTH_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_FOURTH_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FOURTH);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_FIFTH_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_FIFTH_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FIFTH);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_LAST_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_LAST_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_LAST);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_SECONDLAST_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_SECONDLAST_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SECONDLAST);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_THIRDLAST_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_THIRDLAST_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_THIRDLAST);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_FOURTHLAST_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_FOURTHLAST_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FOURTHLAST);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_FIFTHLAST_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_FIFTHLAST_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetInteger(out_value, SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FIFTHLAST);

	return SLIM_E_OK;
}

#define JS_CUSTOM_UTIL_FORMAT_ESCAPE_TARGET SLIM_T("\"\\/\b\f\n\r\t") /* rfc4627 */
#define JS_CUSTOM_UTIL_FORMAT_ESCAPE_TARGET_LEN 8 

static slim_bool
JSCustom_FormatEscapeQuoteSS(TString inout_string, TStringFormatCookie *inout_cookie,
	slim_int in_from_charset, slim_int in_to_charset, slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];
	slim_int len;
	slim_bool ok;
	slim_char *buf;

	SLIM_ASSERT(in_s != slim_nil);
	SLIM_ASSERT(in_len >= 0);

	ok = TString_FormatChar(inout_string, inout_cookie, SLIM_C('"'));
	if (!ok) {
		return slim_false;
	}
	if (in_len == 0) {
		return TString_FormatChar(inout_string, inout_cookie, SLIM_C('"'));
	}
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	len = CharSet_Convert(slim_nil, &ss[0], in_to_charset, in_from_charset);
	
	buf = slim_memory_alloc(len + 1);
	if (buf == slim_nil) {
		return slim_false;
	}
	
	len = CharSet_Convert(buf, &ss[0], in_to_charset, in_from_charset);
	SLIM_SPLIT_SS_SET(ss[0], buf, len);

	while (ss[0].len > 0) {
		slim_i18n_splbefore_delim(&ss[0], in_to_charset, JS_CUSTOM_UTIL_FORMAT_ESCAPE_TARGET, JS_CUSTOM_UTIL_FORMAT_ESCAPE_TARGET_LEN, SLIM_CHARSET_US_ASCII);
		if (ss[1].len > 0) { 
			ok = TString_FormatSS(inout_string, inout_cookie, ss[1].s, ss[1].len);
			if (!ok) {
				break;
			}
		}

		if (ss[0].len <= 0) {
			ok = slim_true;
			break;
		}

		/*
			RFC 4627
			2.5.  Strings

			All Unicode characters may be placed within the
			quotation marks except for the characters that must be escaped:
			quotation mark, reverse solidus, and the control characters (U+0000through U+001F).

			string = quotation-mark *char quotation-mark

			char = unescaped /
			       escape (
			           %x22 /          ; "    quotation mark  U+0022
			           %x5C /          ; \    reverse solidus U+005C
			           %x2F /          ; /    solidus         U+002F
			           %x62 /          ; b    backspace       U+0008
			           %x66 /          ; f    form feed       U+000C
			           %x6E /          ; n    line feed       U+000A
			           %x72 /          ; r    carriage return U+000D
			           %x74 /          ; t    tab             U+0009
			           %x75 4HEXDIG )  ; uXXXX                U+XXXX

			escape = %x5C              ; \

			quotation-mark = %x22      ; "

			unescaped = %x20-21 / %x23-5B / %x5D-10FFFF
		*/

		slim_i18n_splafter_delim(&ss[0], in_to_charset, JS_CUSTOM_UTIL_FORMAT_ESCAPE_TARGET, JS_CUSTOM_UTIL_FORMAT_ESCAPE_TARGET_LEN, SLIM_CHARSET_US_ASCII);
		if (ss[1].len > 0) {
			SLIM_ASSERT(ss[1].len == 1);
			switch (*(ss[1].s)) {
			case '\"': /* quotation mark */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\\""), 2);
				break;
			case '\\': /* reverse solidus */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\\\"), 2);
				break;
			case '/': /* solidus */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\/"), 2);
				break;
			case '\b': /* backspace */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\b"), 2);
				break;
			case '\f': /* form feed */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\f"), 2);
				break;
			case '\n': /* line feed */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\n"), 2);
				break;
			case '\r': /* carriage return */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\r"), 2);
				break;
			case '\t': /* tab */
				ok = TString_FormatSS(inout_string, inout_cookie, SLIM_T("\\t"), 2);
				break;
			default:
				ok = slim_false;
				SLIM_ASSERT(slim_false);
				break;
			}
			if (!ok) {
				break;
			}
		} else {
			ok = slim_true;
			SLIM_ASSERT(ss[1].len == 0);
			/* must be incomplete multibyte character */
			break;
		}
	}

	slim_memory_free(buf);
	if (!ok) {
		return slim_false;
	}
	return TString_FormatChar(inout_string, inout_cookie, SLIM_C('"'));
}

static slim_bool
JSCustom_FormatEscapeQuoteCS(TString inout_string, TStringFormatCookie *inout_cookie,
	slim_int in_from_charset, slim_int in_to_charset, slim_char *in_s)
{
	slim_int len;

	SLIM_ASSERT(in_s != slim_nil);

	len = slim_strlen(in_s);
	return JSCustom_FormatEscapeQuoteSS(inout_string, inout_cookie, in_from_charset, in_to_charset,
		in_s, len);
}

static slim_int
JSCustom_Calendar_getEvents(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, platform_chset;
	slim_bool ok, initial_only;
	slim_time *start_time, *end_time;
	slim_opaque iter;
	slim_char *str;
	TString expr;
	TStringFormatCookie cookie;
	TJSCustomCalendarEventInfo info;
	
	SLIM_ASSERT(in_argc == 3);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_getEvents",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Calendar_getEvents", "in_argv[0] is NULL");
		start_time = slim_nil;
	} else if (type == SLIM_JSCUSTOMVALUE_TYPE_TIME) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Calendar_getEvents", "in_argv[0] is DATE");
		start_time = TJSCustomValue_Time(&in_argv[0]);
		SLIM_ASSERT(start_time != slim_nil);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_getEvents",
			"in_argv[0] must be NULL or DATE");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}
	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Calendar_getEvents", "in_argv[1] is NULL");
		end_time = slim_nil;
	} else if (type == SLIM_JSCUSTOMVALUE_TYPE_TIME) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Calendar_getEvents", "in_argv[1] is DATE");
		end_time = TJSCustomValue_Time(&in_argv[1]);
		SLIM_ASSERT(end_time != slim_nil);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_getEvents",
			"in_argv[1] must be NULL or DATE");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}
	type = TJSCustomValue_Type(&in_argv[2]);
	SLIM_ASSERT(type == SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN);
	initial_only = TJSCustomValue_Boolean(&in_argv[2]);

	platform_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);

	if (start_time != slim_nil) {
		if (end_time != slim_nil) {
			ok = slimJSCustomCalendarStartEnumerateEventPeer(in_user_data, in_instance_id,
				start_time, end_time, initial_only, &iter);
		} else {
			ok = slimJSCustomCalendarStartEnumerateEventPeer(in_user_data, in_instance_id,
				start_time, slim_nil, initial_only, &iter);
		}
	} else {
		if (end_time != slim_nil) {
			ok = slimJSCustomCalendarStartEnumerateEventPeer(in_user_data, in_instance_id,
				slim_nil, end_time, initial_only, &iter);
		} else {
			ok = slimJSCustomCalendarStartEnumerateEventPeer(in_user_data, in_instance_id,
				slim_nil, slim_nil, initial_only, &iter);
		}
	}
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_getEvents",
			"slimJSCustomCalendarStartEnumerateEventPeer() failed");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}
	
	expr = String_NewCS(SLIM_T("["));
	if (expr == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_getEvents", "Insufficient memory");
		slimJSCustomCalendarEndEnumerateEventPeer(in_user_data, in_instance_id, iter);
		return SLIM_E_NOMEM;
	}
	TString_StartFormat(expr, &cookie);
	while (slimJSCustomCalendarNextEventPeer(in_user_data, in_instance_id, iter, &info)) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("{"));
		if (!ok) {
			goto end_string_format;
		}
		/* alarm */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_ALARM) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("alarm:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatInt(expr, &cookie, info.fAlarm);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* class */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_CLASS) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("class:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatInt(expr, &cookie, info.fClass);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* start */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_STARTTIME) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("start:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_JSCustom_FormatTime(expr, &cookie, &info.fStartTime);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* end */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_ENDTIME) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("end:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_JSCustom_FormatTime(expr, &cookie, &info.fEndTime);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* location */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_LOCATION) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("location:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = JSCustom_FormatEscapeQuoteCS(expr, &cookie, platform_chset, TJSThread_CharSet((TJSThread)in_thread), info.fLocation);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* note */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_NOTE) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("note:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = JSCustom_FormatEscapeQuoteCS(expr, &cookie, platform_chset, TJSThread_CharSet((TJSThread)in_thread), info.fNote);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* revision */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_REVISIONTIME) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("revision:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_JSCustom_FormatTime(expr, &cookie, &info.fRevisionTime);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* summary */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_SUMMARY) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("summary:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = JSCustom_FormatEscapeQuoteCS(expr, &cookie, platform_chset, TJSThread_CharSet((TJSThread)in_thread), info.fSummary);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		/* uid */
		if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTINFO_UID) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("uid:"));
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatInt(expr, &cookie, info.fUid);
			if (!ok) {
				goto end_string_format;
			}
			ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
			if (!ok) {
				goto end_string_format;
			}
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T("},"));
		if (!ok) {
			goto end_string_format;
		}
	}
	ok = TString_FormatChar(expr, &cookie, SLIM_C(']'));

end_string_format:
	slimJSCustomCalendarEndEnumerateEventPeer(in_user_data, in_instance_id, iter);
	TString_EndFormat(expr, &cookie);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_getEvents", "Insufficient memory");
		TString_Delete(expr);
		return SLIM_E_NOMEM;
	}

	str = TString_Lock(expr);
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_getEvents", "JSON(%s)", str);
	TJSCustomValue_SetEval(out_result, str);
	TString_Unlock(expr);
	TString_Delete(expr);

	if (TJSCustomValue_Type(out_result) != SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_getEvents", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

enum {
	SLIM_TKID_JSCUSTOM_EVENT_alarm = 0,
	SLIM_TKID_JSCUSTOM_EVENT_class,
	SLIM_TKID_JSCUSTOM_EVENT_start,
	SLIM_TKID_JSCUSTOM_EVENT_end,
	SLIM_TKID_JSCUSTOM_EVENT_location,
	SLIM_TKID_JSCUSTOM_EVENT_note,
	SLIM_TKID_JSCUSTOM_EVENT_revision,
	SLIM_TKID_JSCUSTOM_EVENT_summary,
	SLIM_TKID_JSCUSTOM_EVENT_uid
};

SLIM_PRIVATE slim_char* SLIM_ROM cSlim_EventPropName[] = {
	SLIM_T("alarm"),
	SLIM_T("class"),
	SLIM_T("start"),
	SLIM_T("end"),
	SLIM_T("location"),
	SLIM_T("note"),
	SLIM_T("revision"),
	SLIM_T("summary"),
	SLIM_T("uid")
};

static slim_int
JSCustom_Calendar_setEvent(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, err, len, platform_chset;
	slim_bool ok;
	slim_split_ss ss;
	TFixedString prop;
	TJSObject obj;
	TJSGlueValue value;
	TJSCustomCalendarEventInfo info;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_setEvent",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 1);
	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj = (TJSObject)TJSCustomValue_Object(&in_argv[0]);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_setEvent",
			"in_argv[0] must be OBJECT");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	slim_memset(&info, 0, sizeof(TJSCustomCalendarEventInfo));

	platform_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
		
	/* alarm */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_alarm]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_ALARM;
		info.fAlarm = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEvent", "Event.alarm (%d)",
			info.fAlarm);
	}
	/* class */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_class]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_CLASS;
		info.fClass = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEvent", "Event.class (%d)",
			info.fClass);
	}
	/* start */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_start]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsObj(&value)) {
		ok = TJSGlueValue_GetDate((TJSThread)in_thread, &value, &info.fStartTime);
		if (ok) {
			info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_STARTTIME;
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_setEvent", "Event.start (%d, %d)",
				info.fStartTime.day, info.fStartTime.msec);
		}
	}
	/* end */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_end]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsObj(&value)) {
		ok = TJSGlueValue_GetDate((TJSThread)in_thread, &value, &info.fEndTime);
		if (ok) {
			info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_ENDTIME;
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_setEvent", "Event.end (%d, %d)",
				info.fEndTime.day, info.fEndTime.msec);
		}
	}
	/* location */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_location]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsString(&value) && TJSString_Length(TJSGlueValue_JS((TJSThread)in_thread, &value)) >= 0) {
		ss.s = TJSString_Lock(TJSGlueValue_JS((TJSThread)in_thread, &value));
		ss.len = TJSString_Length(TJSGlueValue_JS((TJSThread)in_thread, &value));
		len = CharSet_Convert(slim_nil, &ss, platform_chset, TJSThread_CharSet((TJSThread)in_thread));
		info.fLocation = slim_memory_alloc(len + 1);
		if (info.fLocation == slim_nil) {
			TJSString_Unlock(TJSGlueValue_JS((TJSThread)in_thread, &value));
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
				"Insufficient memory");
			err = SLIM_E_NOMEM;
			goto exit;
		}
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_LOCATION;
		len = CharSet_Convert(info.fLocation, &ss, platform_chset, TJSThread_CharSet((TJSThread)in_thread));
		info.fLocation[len] = SLIM_C('\0');
		TJSString_Unlock(TJSGlueValue_JS((TJSThread)in_thread, &value));
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEvent", "Event.location (%s)",
			info.fLocation);
	}
	/* note */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_note]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsString(&value) && TJSString_Length(TJSGlueValue_JS((TJSThread)in_thread, &value)) >= 0) {
		ss.s = TJSString_Lock(TJSGlueValue_JS((TJSThread)in_thread, &value));
		ss.len = TJSString_Length(TJSGlueValue_JS((TJSThread)in_thread, &value));
		len = CharSet_Convert(slim_nil, &ss,  platform_chset, TJSThread_CharSet((TJSThread)in_thread));
		info.fNote = slim_memory_alloc(len + 1);
		if (info.fNote == slim_nil) {
			TJSString_Unlock(TJSGlueValue_JS((TJSThread)in_thread, &value));
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
				"Insufficient memory");
			err = SLIM_E_NOMEM;
			goto exit;
		}
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_NOTE;
		len = CharSet_Convert(info.fNote, &ss,  platform_chset, TJSThread_CharSet((TJSThread)in_thread));
		info.fNote[len] = SLIM_C('\0');
		TJSString_Unlock(TJSGlueValue_JS((TJSThread)in_thread, &value));
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEvent", "Event.note (%s)",
			info.fNote);
	};
	/* revision */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_revision]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsObj(&value)) {
		ok = TJSGlueValue_GetDate((TJSThread)in_thread, &value, &info.fRevisionTime);
		if (ok) {
			info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_REVISIONTIME;
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_setEvent", "Event.revision (%d, %d)",
				info.fRevisionTime.day, info.fRevisionTime.msec);
		}
	}
	/* summary */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_summary]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsString(&value) && TJSString_Length(TJSGlueValue_JS((TJSThread)in_thread, &value)) >= 0) {
		ss.s = TJSString_Lock(TJSGlueValue_JS((TJSThread)in_thread, &value));
		ss.len = TJSString_Length(TJSGlueValue_JS((TJSThread)in_thread, &value));
		len = CharSet_Convert(slim_nil, &ss,  platform_chset, TJSThread_CharSet((TJSThread)in_thread));
		info.fSummary = slim_memory_alloc(len + 1);
		if (info.fSummary == slim_nil) {
			TJSString_Unlock(TJSGlueValue_JS((TJSThread)in_thread, &value));
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
				"Insufficient memory");
			err = SLIM_E_NOMEM;
			goto exit;
		}
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_SUMMARY;
		len = CharSet_Convert(info.fSummary, &ss,  platform_chset, TJSThread_CharSet((TJSThread)in_thread));
		info.fSummary[len] = SLIM_C('\0');
		TJSString_Unlock(TJSGlueValue_JS((TJSThread)in_thread, &value));
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEvent", "Event.summary (%s)",
			info.fSummary);
	}
	/* uid */
	prop = FixedString_NewCS(cSlim_EventPropName[SLIM_TKID_JSCUSTOM_EVENT_uid]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEvent",
			"Insufficient memory");
		err = SLIM_E_NOMEM;
		goto exit;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTINFO_UID;
		info.fUid= TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEvent", "Event.uid (%d)",
			info.fUid);
	}	

	ok = slimJSCustomCalendarSetEventPeer(in_user_data, in_instance_id, &info);
	if (ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEvent", "result Event.uid (%d)",
			info.fUid);
		TJSCustomValue_SetInteger(out_result, info.fUid);
		err = SLIM_E_OK;
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_setEvent",
			"slimJSCustomCalendarSetEventPeer() failed");
		TJSCustomValue_SetUndefined(out_result);
		err = SLIM_E_OK;
	}
exit:
	if (info.fLocation != slim_nil) {
		slim_memory_free(info.fLocation);
	}
	if (info.fNote != slim_nil) {
		slim_memory_free(info.fNote);
	}
	if (info.fSummary != slim_nil) {
		slim_memory_free(info.fSummary);
	}

	return err;
}

static slim_int
JSCustom_Calendar_getEventRepeat(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, uid;
	slim_bool ok;
	slim_char *str;
	TString expr;
	TStringFormatCookie cookie;
	TJSCustomCalendarEventRepeatInfo info;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_getEventRepeat",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		uid = TJSCustomValue_Integer(&in_argv[0]);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_getEventRepeat",
			"uid (%d) from in_argv[0]", uid);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_getEventRepeat",
			"in_argv[0] must be INTEGER");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	ok = slimJSCustomCalendarGetEventRepeatPeer(in_user_data, in_instance_id, uid, &info);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_getEventRepeat",
			"slimJSCustomCalendarGetEventRepeatPeer() failed");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}
	expr = String_NewCS(SLIM_T("({"));
	if (expr == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_getEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TString_StartFormat(expr, &cookie);

	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_FREQUENCY) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("frequency:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fFrequency);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_COUNT) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("count:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fCount);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}		
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_INTERVAL) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("interval:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fInterval);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_ENDTIME) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("end:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_JSCustom_FormatTime(expr, &cookie, &info.fEndTime);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_MONTHINYEAR) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("monthInYear:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fMonthInYear);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINWEEK) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("dayInWeek:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fDayInWeek);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_WEEKINMONTH) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("weekInMonth:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fWeekInMonth);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINMONTH) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("dayInMonth:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fDayInMonth);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	if (info.fFlag & SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINYEAR) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("dayInYear:"));
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatInt(expr, &cookie, info.fDayInYear);
		if (!ok) {
			goto end_string_format;
		}
		ok = TString_FormatCS(expr, &cookie, SLIM_T(","));
		if (!ok) {
			goto end_string_format;
		}
	}
	ok = TString_FormatCS(expr, &cookie, SLIM_T("})"));
	
end_string_format:
	TString_EndFormat(expr, &cookie);
	if (!ok) {
		TString_Delete(expr);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_getEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}

	str = TString_Lock(expr);
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_getEventRepeat",
		"JSON (%s)", str);
	TJSCustomValue_SetEval(out_result, str);
	TString_Unlock(expr);
	TString_Delete(expr);

	if (TJSCustomValue_Type(out_result) != SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_getEventRepeat", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

enum {
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_frequency = 0,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_count,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_interval,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_end,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_monthInYear,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_dayInWeek,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_weekInMonth,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_dayInMonth,
	SLIM_TKID_JSCUSTOM_REPEAT_EVENT_dayInYear
};

SLIM_PRIVATE slim_char* SLIM_ROM cSlim_RepeatEventPropName[] = {
	SLIM_T("frequency"),
	SLIM_T("count"),
	SLIM_T("interval"),
	SLIM_T("end"),
	SLIM_T("monthInYear"),
	SLIM_T("dayInWeek"),
	SLIM_T("weekInMonth"),
	SLIM_T("dayInMonth"),
	SLIM_T("dayInYear")
};

static slim_int
JSCustom_Calendar_setEventRepeat(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_bool ok;
	slim_int type, uid;
	TFixedString prop;
	TJSObject obj;
	TJSGlueValue value;
	TJSCustomCalendarEventRepeatInfo info;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_setEventRepeat",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 2);
	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		uid = TJSCustomValue_Integer(&in_argv[0]);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"uid (%d) from in_argv[0]", uid);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_setEventRepeat",
			"in_argv[0] must be INTEGER");
		TJSCustomValue_SetBoolean(out_result, slim_false);
		return SLIM_E_OK;
	}
	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj = (TJSObject)TJSCustomValue_Object(&in_argv[1]);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat object (%08X) from in_argv[1]", obj);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_setEventRepeat",
			"in_argv[1] must be OBJECT");
		TJSCustomValue_SetBoolean(out_result, slim_false);
		return SLIM_E_OK;
	}

	slim_memset(&info, 0, sizeof(TJSCustomCalendarEventRepeatInfo));

	/* frequency */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_frequency]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_FREQUENCY;
		info.fFrequency = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.frequency (%d)", info.fFrequency);
	}
	/* count */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_count]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_COUNT;
		info.fCount = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.count (%d)", info.fCount);
	}
	/* interval */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_interval]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_INTERVAL;
		info.fInterval = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.interval (%d)", info.fInterval);
	}
	/* end */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_end]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsObj(&value)) {
		ok = TJSGlueValue_GetDate((TJSThread)in_thread, &value, &info.fEndTime);
		if (ok) {
			info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_ENDTIME;
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_setEventRepeat",
				"EventRepeat.end (%d, %d)", info.fEndTime.day, info.fEndTime.msec);
		}
	}
	/* monthInYear */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_monthInYear]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_MONTHINYEAR;
		info.fMonthInYear = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.monthInYear (%d)", info.fMonthInYear);
	}
	/* dayInWeek */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_dayInWeek]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINWEEK;
		info.fDayInWeek = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.dayInWeek (%d)", info.fDayInWeek);
	}
	/* weekInMonth */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_weekInMonth]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_WEEKINMONTH;
		info.fWeekInMonth = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.weekInMonth (%d)", info.fWeekInMonth);
	}
	/* dayInMonth */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_dayInMonth]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINMONTH;
		info.fDayInMonth = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.dayInMonth (%d)", info.fDayInMonth);
	}
	/* dayInYear */
	prop = FixedString_NewCS(cSlim_RepeatEventPropName[SLIM_TKID_JSCUSTOM_REPEAT_EVENT_dayInYear]);
	if (prop == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_setEventRepeat",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ok = TJSObject_Get((TJSThread)in_thread, obj, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (ok && TJSGlueValue_IsInt(&value)) {
		info.fFlag |= SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINYEAR;
		info.fDayInYear = TJSGlueValue_Int(&value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_setEventRepeat",
			"EventRepeat.dayInYear (%d)", info.fDayInYear);
	}

	ok = slimJSCustomCalendarSetEventRepeatPeer(in_user_data, in_instance_id, uid, &info);

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Calendar_setEventRepeat",
			"Registered");
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_setEventRepeat",
			"slimJSCustomCalendarSetEventRepeatPeer() failed");
	}
#endif

	TJSCustomValue_SetBoolean(out_result, ok);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Calendar_removeEvent(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, uid;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Calendar_removeEvent",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		uid = TJSCustomValue_Integer(&in_argv[0]);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_removeEvent",
			"uid (%d) from in_argv[0]", uid);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Calendar_removeEvent",
			"in_argv[0] must be INTEGER");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	slimJSCustomCalendarRemoveEventPeer(in_user_data, in_instance_id, uid);
	TJSCustomValue_SetUndefined(out_result);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Calendar_removeEvent", "Removed");

	return SLIM_E_OK;
}

slim_bool
JSCustom_Calendar_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JSCUSTOM_CALENDAR_METHODS];
	TJSCustomAttributeInfo attr_list[SLIM_JSCUSTOM_CALENDAR_ATTRIBUTES];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JSCUSTOM_CALENDAR_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JSCUSTOM_CALENDAR_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getEvents");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 3;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_TIME;
	method_list[0].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_TIME;
	method_list[0].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_EVAL;
	method_list[0].fInvokeProc = JSCustom_Calendar_getEvents;
	method_list[0].fFeature = SLIM_WIDGET_FEATURE_CALENDAR_GETEVENTS;

	method_list[1].fName = SLIM_T("setEvent");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[1].fInvokeProc = JSCustom_Calendar_setEvent;
	method_list[1].fFeature = SLIM_WIDGET_FEATURE_CALENDAR_SETEVENT;

	method_list[2].fName = SLIM_T("getEventRepeat");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 1;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_EVAL;
	method_list[2].fInvokeProc = JSCustom_Calendar_getEventRepeat;
	method_list[2].fFeature = SLIM_WIDGET_FEATURE_CALENDAR_GETEVENTREPEAT;

	method_list[3].fName = SLIM_T("setEventRepeat");
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[3].fArgs = 2;
	method_list[3].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[3].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[3].fInvokeProc = JSCustom_Calendar_setEventRepeat;
	method_list[3].fFeature = SLIM_WIDGET_FEATURE_CALENDAR_SETEVENTREPEAT;

	method_list[4].fName = SLIM_T("removeEvent");
	method_list[4].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[4].fArgs = 1;
	method_list[4].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[4].fInvokeProc = JSCustom_Calendar_removeEvent;
	method_list[4].fFeature = SLIM_WIDGET_FEATURE_CALENDAR_REMOVEEVENT;

	attr_list[0].fName = SLIM_T("DAILY");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[0].fGetterProc = JSCustom_Calendar_DAILY_Getter;
	attr_list[0].fSetterProc = slim_nil;

	attr_list[1].fName = SLIM_T("WEEKLY");
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[1].fGetterProc = JSCustom_Calendar_WEEKLY_Getter;
	attr_list[1].fSetterProc = slim_nil;

	attr_list[2].fName = SLIM_T("MONTHLY");
	attr_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[2].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[2].fGetterProc = JSCustom_Calendar_MONTHLY_Getter;
	attr_list[2].fSetterProc = slim_nil;

	attr_list[3].fName = SLIM_T("YEARLY");
	attr_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[3].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[3].fGetterProc = JSCustom_Calendar_YEARLY_Getter;
	attr_list[3].fSetterProc = slim_nil;

	attr_list[4].fName = SLIM_T("PRIVATE");
	attr_list[4].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[4].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[4].fGetterProc = JSCustom_Calendar_PRIVATE_Getter;
	attr_list[4].fSetterProc = slim_nil;

	attr_list[5].fName = SLIM_T("PUBLIC");
	attr_list[5].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[5].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[5].fGetterProc = JSCustom_Calendar_PUBLIC_Getter;
	attr_list[5].fSetterProc = slim_nil;

	attr_list[6].fName = SLIM_T("CONFIDENTIAL");
	attr_list[6].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[6].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[6].fGetterProc = JSCustom_Calendar_CONFIDENTIAL_Getter;
	attr_list[6].fSetterProc = slim_nil;

	attr_list[7].fName = SLIM_T("JANUARY");
	attr_list[7].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[7].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[7].fGetterProc = JSCustom_Calendar_JANUARY_Getter;
	attr_list[7].fSetterProc = slim_nil;

	attr_list[8].fName = SLIM_T("FEBRUARY");
	attr_list[8].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[8].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[8].fGetterProc = JSCustom_Calendar_FEBRUARY_Getter;
	attr_list[8].fSetterProc = slim_nil;

	attr_list[9].fName = SLIM_T("MARCH");
	attr_list[9].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[9].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[9].fGetterProc = JSCustom_Calendar_MARCH_Getter;
	attr_list[9].fSetterProc = slim_nil;

	attr_list[10].fName = SLIM_T("APRIL");
	attr_list[10].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[10].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[10].fGetterProc = JSCustom_Calendar_APRIL_Getter;
	attr_list[10].fSetterProc = slim_nil;

	attr_list[11].fName = SLIM_T("MAY");
	attr_list[11].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[11].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[11].fGetterProc = JSCustom_Calendar_MAY_Getter;
	attr_list[11].fSetterProc = slim_nil;

	attr_list[12].fName = SLIM_T("JUNE");
	attr_list[12].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[12].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[12].fGetterProc = JSCustom_Calendar_JUNE_Getter;
	attr_list[12].fSetterProc = slim_nil;

	attr_list[13].fName = SLIM_T("JULY");
	attr_list[13].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[13].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[13].fGetterProc = JSCustom_Calendar_JULY_Getter;
	attr_list[13].fSetterProc = slim_nil;

	attr_list[14].fName = SLIM_T("AUGUST");
	attr_list[14].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[14].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[14].fGetterProc = JSCustom_Calendar_AUGUST_Getter;
	attr_list[14].fSetterProc = slim_nil;

	attr_list[15].fName = SLIM_T("SEPTEMBER");
	attr_list[15].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[15].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[15].fGetterProc = JSCustom_Calendar_SEPTEMBER_Getter;
	attr_list[15].fSetterProc = slim_nil;

	attr_list[16].fName = SLIM_T("OCTOBER");
	attr_list[16].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[16].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[16].fGetterProc = JSCustom_Calendar_OCTOBER_Getter;
	attr_list[16].fSetterProc = slim_nil;

	attr_list[17].fName = SLIM_T("NOVEMBER");
	attr_list[17].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[17].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[17].fGetterProc = JSCustom_Calendar_NOVEMBER_Getter;
	attr_list[17].fSetterProc = slim_nil;

	attr_list[18].fName = SLIM_T("DECEMBER");
	attr_list[18].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[18].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[18].fGetterProc = JSCustom_Calendar_DECEMBER_Getter;
	attr_list[18].fSetterProc = slim_nil;

	attr_list[19].fName = SLIM_T("SUNDAY");
	attr_list[19].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[19].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[19].fGetterProc = JSCustom_Calendar_SUNDAY_Getter;
	attr_list[19].fSetterProc = slim_nil;

	attr_list[20].fName = SLIM_T("MONDAY");
	attr_list[20].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[20].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[20].fGetterProc = JSCustom_Calendar_MONDAY_Getter;
	attr_list[20].fSetterProc = slim_nil;

	attr_list[21].fName = SLIM_T("TUESDAY");
	attr_list[21].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[21].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[21].fGetterProc = JSCustom_Calendar_TUESDAY_Getter;
	attr_list[21].fSetterProc = slim_nil;

	attr_list[22].fName = SLIM_T("WEDNESDAY");
	attr_list[22].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[22].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[22].fGetterProc = JSCustom_Calendar_WEDNESDAY_Getter;
	attr_list[22].fSetterProc = slim_nil;

	attr_list[23].fName = SLIM_T("THURSDAY");
	attr_list[23].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[23].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[23].fGetterProc = JSCustom_Calendar_THURSDAY_Getter;
	attr_list[23].fSetterProc = slim_nil;

	attr_list[24].fName = SLIM_T("FRIDAY");
	attr_list[24].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[24].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[24].fGetterProc = JSCustom_Calendar_FRIDAY_Getter;
	attr_list[24].fSetterProc = slim_nil;

	attr_list[25].fName = SLIM_T("SATURDAY");
	attr_list[25].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[25].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[25].fGetterProc = JSCustom_Calendar_SATURDAY_Getter;
	attr_list[25].fSetterProc = slim_nil;

	attr_list[26].fName = SLIM_T("FIRST");
	attr_list[26].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[26].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[26].fGetterProc = JSCustom_Calendar_FIRST_Getter;
	attr_list[26].fSetterProc = slim_nil;

	attr_list[27].fName = SLIM_T("SECOND");
	attr_list[27].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[27].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[27].fGetterProc = JSCustom_Calendar_SECOND_Getter;
	attr_list[27].fSetterProc = slim_nil;

	attr_list[28].fName = SLIM_T("THIRD");
	attr_list[28].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[28].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[28].fGetterProc = JSCustom_Calendar_THIRD_Getter;
	attr_list[28].fSetterProc = slim_nil;

	attr_list[29].fName = SLIM_T("FOURTH");
	attr_list[29].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[29].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[29].fGetterProc = JSCustom_Calendar_FOURTH_Getter;
	attr_list[29].fSetterProc = slim_nil;

	attr_list[30].fName = SLIM_T("FIFTH");
	attr_list[30].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[30].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[30].fGetterProc = JSCustom_Calendar_FIFTH_Getter;
	attr_list[30].fSetterProc = slim_nil;

	attr_list[31].fName = SLIM_T("LAST");
	attr_list[31].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[31].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[31].fGetterProc = JSCustom_Calendar_LAST_Getter;
	attr_list[31].fSetterProc = slim_nil;

	attr_list[32].fName = SLIM_T("SECONDLAST");
	attr_list[32].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[32].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[32].fGetterProc = JSCustom_Calendar_SECONDLAST_Getter;
	attr_list[32].fSetterProc = slim_nil;

	attr_list[33].fName = SLIM_T("THIRDLAST");
	attr_list[33].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[33].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[33].fGetterProc = JSCustom_Calendar_THIRDLAST_Getter;
	attr_list[33].fSetterProc = slim_nil;

	attr_list[34].fName = SLIM_T("FOURTHLAST");
	attr_list[34].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[34].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[34].fGetterProc = JSCustom_Calendar_FOURTHLAST_Getter;
	attr_list[34].fSetterProc = slim_nil;
	
	attr_list[35].fName = SLIM_T("FIFTHLAST");
	attr_list[35].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[35].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[35].fGetterProc = JSCustom_Calendar_FIFTHLAST_Getter;
	attr_list[35].fSetterProc = slim_nil;
	
	object_info.fName = SLIM_T("Calendar");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = JSCustom_Calendar_New;
	object_info.fDeleteProc = JSCustom_Calendar_Delete;
	object_info.fMethods = SLIM_JSCUSTOM_CALENDAR_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JSCUSTOM_CALENDAR_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_WIDGET_FEATURE_CALENDAR;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.calendar"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Calendar_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Calendar_Register", "widget.calendar is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR */
