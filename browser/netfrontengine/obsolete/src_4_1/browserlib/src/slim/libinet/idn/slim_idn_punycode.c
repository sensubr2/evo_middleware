/*
	slim_idn_punycode.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

#define SLIM_PUNYCODE_BASE 36
#define SLIM_PUNYCODE_TMIN 1
#define SLIM_PUNYCODE_TMAX 26
#define SLIM_PUNYCODE_SKEW 38
#define SLIM_PUNYCODE_DAMP 700
#define SLIM_PUNYCODE_INITIAL_BIAS 72
#define SLIM_PUNYCODE_INITIAL_N 0x80
#define SLIM_PUNYCODE_DELIMITER 0x2D

#define slim_punycode_is_basic(cp) ((cp) < 0x00000080)
#define slim_punycode_is_delim(cp) ((cp) == SLIM_PUNYCODE_DELIMITER)

/*
	slim_punycode_decode_digit() returns the numeric value of a basic code point
	in the range 0 to SLIM_PUNYCODE_BASE  - 1, or SLIM_PUNYCODE_BASE 
	if cp does not represent a value.

	basic code point -> the digit value of generalized variable-length integer
*/
static slim_word
slim_punycode_decode_digit(slim_word in_cp)
{
	if (in_cp - 48 < 10)
		return in_cp - 22;
	if (in_cp - 97 < 26)
		return in_cp - 97;
	return SLIM_PUNYCODE_BASE;
}

/*
	slim_punycode_encode_digit() returns the basic code point whose value is d,
	which needs to be in the range 0 to SLIM_PUNYCODE_BASE - 1.

	the digit value of generalized variable-length integer -> basic code point
*/
static slim_char
slim_punycode_encode_digit(slim_word in_cp)
{
	slim_char digit;

	/* 0..25 map to ASCII a..z */
	/* 26..35 map to ASCII 0..9 */

	if (in_cp < 26)
		digit = (slim_char)(in_cp + 22 + 75);
	else
		digit = (slim_char)(in_cp + 22);

	return digit;
}

static slim_word
slim_punycode_bias_adapt(slim_word in_delta, slim_word in_num_points, slim_bool in_first_time)
{
	slim_word k;

	in_delta = (in_first_time ? in_delta / SLIM_PUNYCODE_DAMP : in_delta >> 1);
	in_delta += in_delta / in_num_points;

	for (k = 0; in_delta > ((SLIM_PUNYCODE_BASE - SLIM_PUNYCODE_TMIN) * SLIM_PUNYCODE_TMAX) / 2; k += SLIM_PUNYCODE_BASE) {
		in_delta /= SLIM_PUNYCODE_BASE - SLIM_PUNYCODE_TMIN;
	}

	return k + (SLIM_PUNYCODE_BASE - SLIM_PUNYCODE_TMIN + 1) * in_delta / (in_delta + SLIM_PUNYCODE_SKEW);
}

/*
	Return Value:
		[0, in_limit]	length of encoded string
		SLIM_E_INVAL	too long string
		SLIM_E_GENERIC	generic error
*/
slim_int
slim_punycode_encode(slim_word *in_buf, slim_int in_len, slim_int in_limit, slim_char *out_buf)
{
	slim_int j, h, b, len;
	slim_word  n, delta, bias, m, q, k, t;

	SLIM_ASSERT(in_len > 0);
	SLIM_ASSERT(in_limit > 0);
	SLIM_ASSERT(out_buf != slim_nil);

	/* Initialize the state */

	n = SLIM_PUNYCODE_INITIAL_N;
	delta = len = 0;
	bias =  SLIM_PUNYCODE_INITIAL_BIAS;

	/* Find all basic code points in the input and copy them to the output in order */

	for (j = 0; j < in_len; j++) {
		if (slim_punycode_is_basic(in_buf[j])) {
			if (len >= in_limit)
				return SLIM_E_INVAL;
			out_buf[len++] = (slim_char)(in_buf[j] & 0x0000007f);
		}
	}

	/* h is the number of code points that have been handled, b is the number of basic code points, 
		and len is the number of characters that have been output. */
	h = b = len;

	/* output a SLIM_PUNYCODE_DELIMITER */
	if (b > 0) {
		if (len >= in_limit)
			return SLIM_E_INVAL;
		out_buf[len++] = SLIM_PUNYCODE_DELIMITER;
	}

	/* Handle the non-basic code points in the ascending order of the codepoint value */	
	while (h < in_len) {
		/* m = the minimum code point >= n in the input that haven't been handled */	
		for (m = SLIM_WORD_MAX, j = 0; j < in_len; ++j) {
			if (in_buf[j] >= n && in_buf[j] < m) {
				m = in_buf[j];
			}
		}
		if (m - n > (SLIM_WORD_MAX - delta) / (h + 1)) {
			return SLIM_E_GENERIC;
		}

		/* Increase delta */
		delta += (m - n) * (h + 1);
		n = m; 
		for (j = 0; j < in_len; ++j) {
			if (in_buf[j] < n) {
				if (++delta == 0) {
					return SLIM_E_GENERIC;
				}
			}
			if (in_buf[j] == n) {
				/* code point -> generalized variable-length integer -> basic code point */
				for (q = delta, k = SLIM_PUNYCODE_BASE; ; k += SLIM_PUNYCODE_BASE) {
					if (len >= in_limit) {
						return SLIM_E_INVAL;
					}
					/* generate each threshold t */
					t = k <= bias ? SLIM_PUNYCODE_TMIN :
					k >= bias + SLIM_PUNYCODE_TMAX ? SLIM_PUNYCODE_TMAX : k - bias;
					/* digit value of generalized variable-length integer -> basic code point */
					if (q < t) {
						break;
					}
					out_buf[len++] = slim_punycode_encode_digit(t + (q - t) % (SLIM_PUNYCODE_BASE - t));
					q = (q - t) / (SLIM_PUNYCODE_BASE - t);
				}
				if (len >= in_limit) {
					return SLIM_E_INVAL;
				}
				out_buf[len++] = slim_punycode_encode_digit(q);
				bias = slim_punycode_bias_adapt(delta, h + 1, h == b);
				delta = 0;
				++h;
			}
		}
		++delta;
		++n;
	}

	return len;
}

/*
	Return Value:
		[0, in_limit]	length of encoded string
		SLIM_E_INVAL	too long string
		SLIM_E_GENERIC	generic error
*/
slim_int
slim_punycode_decode(slim_word *in_buf, slim_int in_len, slim_int in_limit, slim_word *out_buf)
{
	slim_int n, j, in, b, len, oldi;
	slim_word i, bias, w, digit, k, t;

	SLIM_ASSERT(in_len > 0);
	SLIM_ASSERT(in_limit > 0);
	SLIM_ASSERT(out_buf != slim_nil);

	/* Initialize the state: */

	n = SLIM_PUNYCODE_INITIAL_N;
	len = i = 0;
	bias = SLIM_PUNYCODE_INITIAL_BIAS;

	/* Handle the basic code points:  Let b be the number of input code */
	/* points before the last delimiter, or 0 if there is none, then    */
	/* copy the first b code points to the output.                      */

	for (b = j = 0;  j < in_len;  ++j) {
		if (slim_punycode_is_delim(in_buf[j]))
			b = j;
	}

	if (b > in_limit)
		return SLIM_E_INVAL;

	for (j = 0;  j < b;  ++j) {
		if (!slim_punycode_is_basic(in_buf[j]))
			return SLIM_E_GENERIC;
		if (len >= in_limit)
			return SLIM_E_INVAL;
		out_buf[len++] = in_buf[j];
	}

	/* Main decoding loop:  Start just after the last delimiter if any  */
	/* basic code points were copied; start at the beginning otherwise. */

	for (in = b > 0 ? b + 1 : 0; in < in_len;  ++len) {

		/* in is the index of the next character to be consumed, and */
		/* len is the number of code points in the output array.     */

		/* Decode a generalized variable-length integer into delta,  */
		/* which gets added to i.  The overflow checking is easier   */
		/* if we increase i as we go, then subtract off its starting */
		/* value at the end to obtain delta.                         */

		for (oldi = i, w = 1, k = SLIM_PUNYCODE_BASE; ; k += SLIM_PUNYCODE_BASE) {
			if (in >= in_len)
				return SLIM_E_GENERIC;
			/* basic code point -> the digit value of generalized variable-length integer */
			digit = slim_punycode_decode_digit(in_buf[in++]);
			if (digit >= SLIM_PUNYCODE_BASE)
				return SLIM_E_GENERIC;
			if (digit > (SLIM_WORD_MAX - i) / w)
				return SLIM_E_GENERIC;
			i += digit * w;
			t = k <= bias ? SLIM_PUNYCODE_TMIN :     
			k >= bias + SLIM_PUNYCODE_TMAX ? SLIM_PUNYCODE_TMAX : k - bias;
			if (digit < t)
				break;
			if (w > SLIM_WORD_MAX / (SLIM_PUNYCODE_BASE - t))
				return SLIM_E_GENERIC;
			w *= (SLIM_PUNYCODE_BASE - t);
		}

		bias = slim_punycode_bias_adapt(i - oldi, len + 1, oldi == 0);

		/* i was supposed to wrap around from len+1 to 0,  */
		/* incrementing n each time, so we'll fix that now: */

		if (i / (len  + 1) > SLIM_WORD_MAX - n)
			return SLIM_E_GENERIC;
		n += i / (len  + 1);
		i %= (len  + 1);

		/* Insert n at position i of the output: */

		if (len >= in_limit)
			return SLIM_E_INVAL;

		slim_memmove(out_buf + i + 1, out_buf + i, (len - i) * sizeof(slim_word));
		out_buf[i++] = n;
	}

	return len;
}
