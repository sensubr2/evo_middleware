/*
	slim_custom_ucspua.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

static slim_int
pua_sjis_to_ucs2(slim_byte *in_ch, slim_int in_bytes)
{
	slim_int sjis, index, num, code;
	slim_byte i2;
	
	if(in_bytes != 2)
		return -1;
	sjis = ((in_ch[0] << 8) & 0xFF00) | (in_ch[1] & 0x00FF);
	if(sjis < 0xF040 || 0xF9FC < sjis)
		return -1;

	index = sjis - 0xF040;
	i2 = (slim_byte)index;

	if (i2 < (0xFD - 0x40)) {
		num = (index >> 8) * (0xFD - 0x40) + i2;
		if (in_ch[1] > 0x7F)
			num--;
		num = num - (in_ch[0] - 0xF0);
		code = 0xE000 + num;
		return code;
	}
	return -1;
}

static slim_int
pua_ucs2_to_sjis(slim_word in_pua_ucs4, slim_byte *out_ch)
{
	slim_int num;
	slim_int val = 0xFD - 0x40 - 1;

	if (in_pua_ucs4 < 0xE000 || 0xE757 < in_pua_ucs4)
		return -1;

	num = in_pua_ucs4 - 0xE000;
	out_ch[0] = (slim_byte)(0xF0 + (num / val));
	out_ch[1] = (slim_byte)(0x40 + (num % val));
	if (out_ch[1] > 0x7E)
		out_ch[1]++;
	return 2;
}

SLIM_API slim_int
slimUCSPUAConvCharToPUACustom(slim_byte *in_ch, slim_int in_bytes, slim_int in_src_encoding)
{
	if (in_src_encoding == SLIM_CHARSET_SHIFT_JIS)
		return pua_sjis_to_ucs2(in_ch, in_bytes);
	return -1;
}

/* NOTE: out_ch has SLIM_I18NCHAR_MAXBUFLEN bytes. */
SLIM_API slim_int
slimUCSPUAConvCharFromPUACustom(slim_word in_pua_ucs4, slim_byte *out_ch, slim_int in_dest_encoding)
{
	if (in_dest_encoding == SLIM_CHARSET_SHIFT_JIS)
		return pua_ucs2_to_sjis(in_pua_ucs4, out_ch);
	return -1;
}

