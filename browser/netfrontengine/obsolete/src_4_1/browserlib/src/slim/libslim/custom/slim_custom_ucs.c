/*
	slim_custom_ucs.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <libslim/custom/ucstable.h>
#include <libslim/custom/ucsconf.h>
#include <libslim/custom/ucnfrslv.h>

#define UCSCUSTOM_PREFERRED_ENCODING SLIM_CHARSET_UCS_2BE

/* converter */
static slim_int
ucs_convert_write_error_code(slim_byte **inout_ptr, slim_int in_dest_encoding)
{
	slim_int num, written_len;
	TI18NChar to_ch;
	slim_byte *ptr;
	ptr = *inout_ptr;

	switch (in_dest_encoding) {
	case SLIM_CHARSET_UTF_8:
		/* set replacement char 0xFFFD (zero width white space) */
		to_ch.fCharSet = SLIM_CHARSET_UTF_8;
		to_ch.fType = SLIM_I18NCHAR_TYPE_UCS_UTF8;
		to_ch.fSubType = 0x03;
		to_ch.fBytes = 0x03;
		to_ch.fChar[0] = 0xef;
		to_ch.fChar[1] = 0xbf;
		to_ch.fChar[2] = 0xbd;

		SLIM_I18N_CONVCH_WRITE_CHAR(ptr, &to_ch, num);
		written_len = to_ch.fBytes;
		break;
	case SLIM_CHARSET_SHIFT_JIS:
		/* set ZENKAKU space */
		TI18NChar_Init(&to_ch, SLIM_CHARSET_SHIFT_JIS);
		to_ch.fBytes = 2;
		to_ch.fChar[0] = (slim_char)(0x81);
		to_ch.fChar[1] = (slim_char)(0x40);

		SLIM_I18N_CONVCH_WRITE_CHAR(ptr, &to_ch, num);
		written_len = to_ch.fBytes;
		break;
	default:
		/* set space, zero width white space at each encode is the best. */
		TI18NChar_Init(&to_ch, in_dest_encoding);
		to_ch.fBytes = 1;
		to_ch.fChar[0] = (slim_char)(0x20);
		SLIM_I18N_CONVCH_WRITE_CHAR(ptr, &to_ch, num);
		written_len = to_ch.fBytes;
		break;
	}
	*inout_ptr = ptr;
	return written_len;
}

static slim_int
ucs_convert(slim_byte *in_s, slim_int in_bytes, slim_int in_src_encoding, slim_byte *out_buf, slim_int in_dest_encoding, slim_int *out_read_bytes)
{
	slim_int read_len, num, written_len;
	slim_byte *ptr;
	TI18NChar from_ch, medi_ch, to_ch;
	TI18NString str;
	TI18NStringIterator itr;
	slim_i18n_convch_proc src_proc, dest_proc;
	slim_int read_bytes;

	src_proc = UCSConvCharInfo_Find(in_src_encoding)->fToUCS2;
	dest_proc = UCSConvCharInfo_Find(in_dest_encoding)->fFromUCS2;
	if(!src_proc || !dest_proc) {
		TI18NString_Init(&str, in_s, in_bytes, in_src_encoding);
		return TI18NString_Trim(&str, out_read_bytes, out_buf);
	}

	ptr = out_buf;
	written_len = 0;

	if (TCharSetInfo_IsGLASCII(CharSetInfo_IDToInfo(in_src_encoding)) &&
		TCharSetInfo_IsGLASCII(CharSetInfo_IDToInfo(in_dest_encoding)) && ptr != slim_nil) {
		while (in_bytes > 0 && *in_s < 0x80) {
			*ptr++ = *in_s++;
			written_len++;
			in_bytes--;
		}
	}
	read_bytes = written_len;

	TI18NString_Init(&str, in_s, in_bytes, in_src_encoding);
	TI18NString_Head(&str, &itr);
	while(!TI18NStringIterator_IsEnd(&itr)){
		from_ch = *TI18NStringIterator_CurChar(&itr);
		read_len = TI18NStringIterator_ReadLen(&itr);
		if(read_len == 0)
			break;
		TI18NStringIterator_Next(&itr);
		if (from_ch.fBytes < 0) {
			written_len += ucs_convert_write_error_code(&ptr, in_dest_encoding);
			continue;
		}
		(*src_proc)(&from_ch, &medi_ch);
		if(medi_ch.fBytes < 0)
			continue;

		(*dest_proc)(&medi_ch, &to_ch);
		if (to_ch.fBytes < 0) {
			written_len += ucs_convert_write_error_code(&ptr, in_dest_encoding);
			continue;
		}

		SLIM_I18N_CONVCH_WRITE_CHAR(ptr, &to_ch, num);
		written_len += to_ch.fBytes;
	}
	*out_read_bytes = TI18NStringIterator_Offset(&itr) + read_bytes;
	return written_len;
}

/*
 * API
 */

SLIM_API slim_int
slimUCSGetPreferredEncodingCustom(void)
{
	return UCSCUSTOM_PREFERRED_ENCODING;
}

SLIM_API void
slimUCSSupportedEncodingCustom(slim_int *inout_src_enc, slim_int *inout_dest_enc)
{
	*inout_src_enc = UCSConvCharInfo_Find(*inout_src_enc)->fSrcEncoding;
	*inout_dest_enc = UCSConvCharInfo_Find(*inout_dest_enc)->fDestEncoding;
}

SLIM_API slim_int
slimUCSConvToUCSCustom(slim_byte *in_s, slim_int in_bytes, slim_int in_src_encoding, slim_byte *out_buf, slim_int in_dest_encoding, slim_int *out_read_bytes)
{
	return ucs_convert(in_s, in_bytes, in_src_encoding, out_buf, in_dest_encoding, out_read_bytes);
}

SLIM_API slim_int
slimUCSConvFromUCSCustom(slim_byte *in_s, slim_int in_bytes, slim_int in_src_encoding, slim_byte *out_buf, slim_int in_dest_encoding, slim_int *out_read_bytes)
{
	return ucs_convert(in_s, in_bytes, in_src_encoding, out_buf, in_dest_encoding, out_read_bytes);
}
