/* LICENSE_CODE JUNGO */
/* SYNC: rg/pkg/util/base64.c <-> project/tools/util/base64.c */

#include <string.h>
#include "str.h"
#include "base64.h"

int base64_enc_sz(int dec_sz)
{
	return (dec_sz + 2) / 3 * 4;
}

int base64_dec_sz(int enc_sz)
{
	return enc_sz / 4 * 3;
}

int base64_enc(char *buf, int buf_len, char *str, int slen)
{
	static char al[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
	"0123456789+/";
	char *s = str;
	char *p_end = buf+buf_len;
	char *p = buf;

	while (p < p_end)
	{
	char p_1 = p+1 >= p_end ? 0 : *(p+1);
	char p_2 = p+2 >= p_end ? 0 : *(p+2);

	if (s >= str+slen-4)
		return -1;
	*(s++) = al[(*p >> 2) & 0x3F];
	*(s++) = al[((*p << 4) & 0x30) | ((p_1 >> 4) & 0x0F)];
	*s = *(s+1) = '=';
	*(s+2) = 0;
	if (++p >= p_end)
	{
		s+=2;
		break;
	}
	*(s++) = al[((*p << 2) & 0x3C) | ((p_2 >> 6) & 0x03)];
	if (++p >= p_end)
	{
		s++;
		break;
	}
	*(s++) = al[*(p++) & 0x3F];
	}
	*s = 0;
	return s - str;
}

#define DECODE_ERROR 0xffffffff

/* inverse of base64 chars */
static signed char pos_array[] = {
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62, -1, -1, -1, 63,
	52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1,
	-1,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,
	15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, -1,
	-1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
	41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};

static unsigned int token_decode(const unsigned char *token,
	unsigned int *marker)
{
	int i;
	unsigned int val = 0;

	if (strlen((char *)token) < 4)
	return DECODE_ERROR;
	for (i = 0; i < 4; i++) {
	val *= 64;
	if (token[i] == '=')
		(*marker)++;
	else if (*marker > 0)
		return DECODE_ERROR;
	else
		val += pos_array[token[i]];
	}
	if (*marker > 2)
	return DECODE_ERROR;
	return val;
}

int base64_dec(char *str, int slen, char *buf, int buf_len)
{
	unsigned char *p, *p_end = (unsigned char *)str + slen;
	unsigned char *q, *q_end = (unsigned char *)buf + buf_len;
 
	q = (unsigned char *)buf;
	for (p = (unsigned char *)str;
	*p && p<p_end && (*p == '=' || pos_array[(unsigned) *p] != -1);
	p += 4)
	{
	unsigned int marker = 0;
	unsigned int val = token_decode(p, &marker);
	if (val == DECODE_ERROR)
		return -1;
	if (q+3 > q_end+marker)
		return -1; /* buffer overrun */
	*q++ = (val >> 16) & 0xff;
	if (marker < 2)
		*q++ = (val >> 8) & 0xff;
	if (marker < 1)
		*q++ = val & 0xff;
	}
	return q - (unsigned char *) buf;
}

