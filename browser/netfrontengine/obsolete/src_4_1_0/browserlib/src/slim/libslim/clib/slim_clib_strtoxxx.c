/*
	slim_clib_strtoxxx.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* variable */

SLIM_ROM slim_byte cSlim_clib_tolower_table[256] = {
	  0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15,
	 16,  17,  18,  19,  20,  21,  22,  23,  24,  25,  26,  27,  28,  29,  30,  31,
	 32,  33,  34,  35,  36,  37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,
	 48,  49,  50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,  63,
	 64,  97,  98,  99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
	112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122,  91,  92,  93,  94,  95,
	 96,  97,  98,  99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
	112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
	128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
	144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
	160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
	176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
	192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
	208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
	224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
	240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

SLIM_ROM slim_byte cSlim_clib_toupper_table[256] = {
	  0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15,
	 16,  17,  18,  19,  20,  21,  22,  23,  24,  25,  26,  27,  28,  29,  30,  31,
	 32,  33,  34,  35,  36,  37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,
	 48,  49,  50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,  63,
	 64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,  76,  77,  78,  79,
	 80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  90,  91,  92,  93,  94,  95,
	 96,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,  76,  77,  78,  79,
	 80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  90, 123, 124, 125, 126, 127,
	128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
	144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
	160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
	176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
	192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
	208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
	224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
	240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

/* API */

slim_int
slim_ctoi(slim_char in_c)
{
	slim_int c;

	SLIM_ENTER(slim_ctoi);

	if (slim_isdigit(in_c))
		return in_c - SLIM_C('0');
	c = slim_tolower(in_c);
	if (slim_isalpha(c))
		return c - SLIM_C('a') + 10;
	return -1;
}

/*
	If the correct value is outside the range of representable values, 
	SLIM_INT_MAX or SLIM_INT_MIN is returned.
*/
slim_int
slim_ss_safe_strtoi(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len, slim_int in_base, slim_bool *out_overflow)
{
	slim_char *s, *t;
	slim_int slen, m, n;
	slim_bool positive;
	slim_bool overflow;
	slim_int limit;

	SLIM_ENTER(slim_ss_strtoi);

	s = in_s; slen = in_len;
	slim_ss_skipwhite(&s, &slen);
	positive = slim_true;
	overflow = slim_false;
	if (slen >= 1){
		if (s[0] == SLIM_C('-')){
			positive = slim_false;
			SLIM_SS_INC(s, slen);
		}else if (s[0] == SLIM_C('+')){
			SLIM_SS_INC(s, slen);
		}
	}
	if (in_base == 16 && slen >= 2 && s[0] == SLIM_C('0') && slim_tolower(s[1]) == SLIM_C('x'))
		SLIM_SS_FORWARD(s, slen, 2);
	if (in_base == 0){
		if (slen >= 1 && s[0] == SLIM_C('0')){
			if (slen >= 2 && slim_tolower(s[1]) == SLIM_C('x')){
				in_base = 16;
				SLIM_SS_FORWARD(s, slen, 2);
			}else{
				in_base = 8;
			}
		}else{
			in_base = 10;
		}
	}
	t = s;
	n = 0;
	limit = SLIM_INT_MAX / in_base;
	while (slen > 0){
		m = slim_ctoi(s[0]);
		if (m < 0 || in_base <= m)
			break;
		if (n > limit)
			overflow = slim_true;
		n *= in_base;
		if (n > SLIM_INT_MAX - m)
			overflow = slim_true;
		n += m;
		SLIM_SS_INC(s, slen);
	}
	if (out_s || out_len){
		if (s != t){
			if (out_s) *out_s = s;
			if (out_len) *out_len = slen;
		}else{
			if (out_s) *out_s = in_s;
			if (out_len) *out_len = in_len;
		}
	}
	if(out_overflow) *out_overflow = overflow;
	
	if(overflow == slim_true)
		return positive ? SLIM_INT_MAX : SLIM_INT_MIN;
	return positive ? n : -n;
}

/*
	If the correct value is outside the range of representable values, 
	SLIM_UINT_MAX is returned.
*/
slim_word
slim_ss_safe_strtoui32(slim_char *in_s, slim_int in_len, slim_char **out_s, slim_int *out_len, slim_int in_base, slim_bool *out_overflow)
{
	slim_char *s, *t;
	slim_int slen, m;
	slim_word n, limit;
	slim_bool overflow;

	SLIM_ENTER(slim_ss_strtoui32);

	s = in_s; slen = in_len;
	overflow = slim_false;
	slim_ss_skipwhite(&s, &slen);
	if (slen >= 1){
		if (s[0] == SLIM_C('+')){
			SLIM_SS_INC(s, slen);
		}
	}
	if (in_base == 16 && slen >= 2 && s[0] == SLIM_C('0') && slim_tolower(s[1]) == SLIM_C('x'))
		SLIM_SS_FORWARD(s, slen, 2);
	if (in_base == 0){
		if (slen >= 1 && s[0] == SLIM_C('0')){
			if (slen >= 2 && slim_tolower(s[1]) == SLIM_C('x')){
				in_base = 16;
				SLIM_SS_FORWARD(s, slen, 2);
			}else{
				in_base = 8;
			}
		}else{
			in_base = 10;
		}
	}
	t = s;
	n = 0;
	limit = SLIM_UINT_MAX / in_base;
	while (slen > 0){
		m = slim_ctoi(s[0]);
		if (m < 0 || in_base <= m)
			break;
		if (n > limit)
			overflow = slim_true;
		n *= in_base;
		if (n > SLIM_UINT_MAX - m)
			overflow = slim_true;
		n += m;
		SLIM_SS_INC(s, slen);
	}
	if (out_s || out_len){
		if (s != t){
			if (out_s) *out_s = s;
			if (out_len) *out_len = slen;
		}else{
			if (out_s) *out_s = in_s;
			if (out_len) *out_len = in_len;
		}
	}
	if(out_overflow) *out_overflow = overflow;

	if(overflow == slim_true)
		return SLIM_UINT_MAX;
	return n;
}
