/*
	slim_depot_util.c
	Copyright(c) 2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <jsb/jsbinding.h>

static slim_bool
slim_collect_digit_decimal_html5(slim_char **inout_str, slim_int *inout_len, sii_double *out_value)
{
	slim_char c;
	slim_char *str, *past;
	sii_double value, tmp_value, divisor;

	/*
	 * This function uses sii_double to represent integer
	 * and doesn't concern about SII_DBL_MAX_10_EXP.
	 */
	str = (*inout_str);
	past = str + (*inout_len);
	value = 0;
	divisor = 1.0;
	while (str < past && slim_isdigit(*str)) {
		c = (*str);
		divisor *= 10;
		tmp_value = value + ((c - SLIM_C('0')) / divisor);
		if (tmp_value < value) {
			/* Error: value overflows range of sii_double */
			return slim_false;
		} else {
			value = tmp_value;
		}
		str++;
	}
	if (str == (*inout_str)) {
		return slim_false;
	} else {
		(*inout_str) = str;
		(*inout_len) = past - str;
		(*out_value) = value;
		return slim_true;
	}
}

static slim_bool
slim_collect_digit_integer_html5(slim_char **inout_str, slim_int *inout_len, sii_double *out_value)
{
	slim_char c;
	slim_char *str, *past;
	sii_double value, tmp_value;

	/*
	 * This function uses sii_double to represent integer
	 * and doesn't concern about SII_DBL_MAX_10_EXP.
	 */
	str = (*inout_str);
	past = str + (*inout_len);
	value = 0;
	while (str < past && slim_isdigit(*str)) {
		c = (*str);
		tmp_value = (value * 10) + (c - SLIM_C('0'));
		if (tmp_value < value) {
			/* Error: value overflows range of sii_double */
			return slim_false;
		} else {
			value = tmp_value;
		}
		str++;
	}
	if (str == (*inout_str)) {
		return slim_false;
	} else {
		(*inout_str) = str;
		(*inout_len) = past - str;
		(*out_value) = value;
		return slim_true;
	}
}

slim_bool
slim_depot_parse_string_html5_floatingpointnumber(slim_char *in_str, slim_int in_len, slim_double *out_value)
{
	slim_char c;
	slim_char *past;
	sii_double value, divisor, collected_value, exponent;

	/* See HTML5 spec. http://www.w3.org/TR/html5/common-microsyntaxes.html#rules-for-parsing-floating-point-number-values */

	/* 3.Let value have the value 1. */
	value = 1;
	/* 4.Let divisor have the value 1. */
	divisor = 1;
	/* 5.Let exponent have the value 1. */
	exponent = 1;

	past = in_str + in_len;
	if ((*in_str) == 0x2D) {
		/* 8.If the character indicated by position is a U+002D HYPHEN-MINUS character (-): */
		/* 8.1.Change value and divisor to -1. */
		value = divisor = -1;
		/* 8.2.Advance position to the next character. */
		in_str++; in_len--;
		if (in_str >= past) {
			/* 8.3.If position is past the end of input, return an error. */
			return slim_false;
		}
	}
	/* 10.Collect a sequence of characters in the range U+0030 DIGIT ZERO (0) to U+0039 DIGIT NINE (9),
	   and interpret the resulting sequence as a base-ten integer. Multiply value by that integer. */
	if (!slim_collect_digit_integer_html5(&in_str, &in_len, &collected_value)) {
		/* CAUTION: This is rein_striction of this function. */
		return slim_false;
	}
	value *= collected_value;
	if (in_str >= past) {
		/* 11.If position is past the end of input, jump to the step labeled conversion. */
		goto conversion;
	}
	c = (*in_str);
	if (c == 0x2E) {
		/* 12.If the character indicated by position is a U+002E FULL STOP (.), run these substeps: */
		/* 12.1.Advance position to the next character. */
		in_str++;
		in_len--;
		c = (*in_str);
		if (in_str >= past) {
			/* CAUTION: This is a spec violation. 12.2. says the string is valid float number.
			            But Opera 11.01 rejects this format. */
			return slim_false;
		}
		/* 12.3.Fraction loop: Multiply divisor by ten. */
		if (!slim_collect_digit_decimal_html5(&in_str, &in_len, &collected_value)) {
			/* CAUTION: This is rein_striction of this function. */
			return slim_false;
		}
		value += (collected_value / divisor);
	}
	c = (*in_str);
	if ((c == 0x65) || (c == 0x45)) {
		/* 13.If the character indicated by position is a U+0065 LATIN SMALL LETTER E character (e)
		   or a U+0045 LATIN CAPITAL LETTER E character (E), run these substeps: */
		/* 13.1.Advance position to the next character. */
		in_str++;
		in_len = past - in_str;
		if (in_str >= past) {
			/* 13.2.If position is past the end of input, then jump to the step labeled conversion. */
			goto conversion;
		}
		c = (*in_str);
		if (c == 0x2D) {
			/* 13.3.If the character indicated by position is a U+002D HYPHEN-MINUS character (-): */
			/* 13.3.1.Change exponent to -1. */
			exponent = -1;
			/* 13.3.2.Advance position to the next character. */
			in_str++;
			in_len = past - in_str;
			if (in_str >= past) {
				/* 13.3.3.If position is past the end of input, then jump to the step labeled conversion. */
				goto conversion;
			}
		} else if (c == 0x2B) {
			/* (13.3.) Otherwise, if the character indicated by position is a U+002B PLUS SIGN character (+): */
			/* (13.3.1.) Advance position to the next character. */
			in_str++;
			in_len = past - in_str;
			if (in_str >= past) {
				/* (13.3.2.)If position is past the end of input, then jump to the step labeled conversion. */
				goto conversion;
			}
		}
		c = (*in_str);
		/* 13.5.Collect a sequence of characters in the range U+0030 DIGIT ZERO (0) to U+0039 DIGIT NINE (9),
		   and interpret the resulting sequence as a base-ten integer. Multiply exponent by that integer. */
		if (!slim_collect_digit_integer_html5(&in_str, &in_len, &collected_value)) {
			/* CAUTION: This is rein_striction of this function. */
			return slim_false;
		}
		if (collected_value != 0) {
			value *= jsFMath_pow(10, (exponent * collected_value));
		}
	}
conversion:
	if (in_len >= 1)
		return slim_false;
	if ((value >= SII_DBL_MAX) || (value <= (-SII_DBL_MAX))) {
		/* 16.If rounded-value is 2^1024 or 2^(-1024), return an error. */
		return slim_false;
	}
	(*out_value) = (slim_double)value;
	return slim_true;
}

slim_int
slim_depot_parse_string_html5_step(slim_char *in_str, slim_int in_len, slim_double *out_value)
{
	slim_int type;

	/*
	 * The step attribute,
	 * if specified, must either have a value that is a valid floating point number
	 * that parses to a number that is greater than zero,
	 * or must have a value that is an ASCII case-insensitive match for the string "any".
	 * http://www.w3.org/TR/html5/common-input-element-attributes.html#the-step-attribute
	 */

	if (slim_ss_istreq_ss(in_str, in_len, SLIM_T("any"), 3)) {
		type = SLIM_PAGEINPUT_FLOAT_ANY;
	} else if (slim_depot_parse_string_html5_floatingpointnumber(in_str, in_len, out_value) && ((*out_value) >= 0)) {
		type = SLIM_PAGEINPUT_FLOAT_NUMBER;
	} else {
		type = SLIM_PAGEINPUT_FLOAT_NONE;
	}

	return type;
}
